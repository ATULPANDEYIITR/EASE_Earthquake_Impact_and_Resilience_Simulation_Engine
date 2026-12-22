import json
import pathlib
import subprocess
import sys
import tempfile
import unittest


EXECUTABLE = pathlib.Path(sys.argv[1]).resolve()
sys.argv = [sys.argv[0]]


class EaseCliTests(unittest.TestCase):
    def run_cli(self, *arguments):
        return subprocess.run(
            [str(EXECUTABLE), *arguments],
            check=False,
            capture_output=True,
            text=True,
        )

    def test_json_output_is_valid_and_contains_results(self):
        result = self.run_cli("--format", "json")
        self.assertEqual(result.returncode, 0, result.stderr)
        document = json.loads(result.stdout)
        self.assertIn("peak_ground_acceleration_g", document["results"])
        self.assertIn("pga_equation", document["model_assumptions"])
        self.assertEqual(set(document["results"]["damage_distribution_percent"]),
                         {"no_damage", "slight", "moderate", "severe", "collapse"})
        state_counts = document["results"]["expected_buildings_by_damage_state"]
        self.assertAlmostEqual(sum(state_counts.values()), document["inputs"]["building_count"], delta=0.01)
        self.assertIn("expected_severe_or_collapsed_buildings", document["results"])
        self.assertNotIn("expected_uninhabitable_buildings", document["results"])
        self.assertIn("weighted_occupant_exposure_indicator_people_equivalent", document["results"])
        self.assertIn("not a headcount", document["model_assumptions"]["occupant_exposure_indicator"])

    def test_cli_overrides_scenario_file(self):
        scenario = pathlib.Path(__file__).parent.parent / "examples" / "illustrative_urban.scenario"
        result = self.run_cli("--input", str(scenario), "--magnitude", "7.1", "--format", "json")
        self.assertEqual(result.returncode, 0, result.stderr)
        document = json.loads(result.stdout)
        self.assertEqual(document["inputs"]["magnitude"], 7.1)

    def test_invalid_value_returns_nonzero(self):
        result = self.run_cli("--magnitude", "99")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("magnitude must be between", result.stderr)

    def test_unknown_argument_returns_nonzero(self):
        result = self.run_cli("--not-a-real-option")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("unknown option", result.stderr)

    def test_negative_integer_override_is_rejected(self):
        result = self.run_cli("--population", "-1")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("non-negative integer", result.stderr)

    def test_non_finite_float_override_is_rejected(self):
        result = self.run_cli("--magnitude", "nan")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("invalid numeric value", result.stderr)

    def test_version_and_help(self):
        version = self.run_cli("--version")
        self.assertEqual(version.returncode, 0)
        self.assertIn("EASE 1.0.0", version.stdout)
        help_result = self.run_cli("--help")
        self.assertEqual(help_result.returncode, 0)
        self.assertIn("--magnitude", help_result.stdout)

    def test_json_escapes_scenario_names(self):
        with tempfile.TemporaryDirectory() as directory:
            scenario_path = pathlib.Path(directory) / "quoted.scenario"
            scenario_path.write_text('scenario_name = District "North" \\\\ Zone\nmagnitude = 5.8\n', encoding="utf-8")
            result = self.run_cli("--input", str(scenario_path), "--format", "json")
            self.assertEqual(result.returncode, 0, result.stderr)
            document = json.loads(result.stdout)
            self.assertEqual(document["scenario_name"], 'District "North" \\\\ Zone')

    def test_output_cannot_overwrite_input_scenario(self):
        scenario = pathlib.Path(__file__).parent.parent / "examples" / "illustrative_urban.scenario"
        result = self.run_cli("--input", str(scenario), "--output", str(scenario))
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("must not overwrite", result.stderr)

    def test_output_file_is_written(self):
        with tempfile.TemporaryDirectory() as directory:
            output_path = pathlib.Path(directory) / "result.json"
            result = self.run_cli("--format", "json", "--output", str(output_path))
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(json.loads(output_path.read_text(encoding="utf-8"))["model"],
                             "EASE illustrative screening model v1.0.0")


if __name__ == "__main__":
    unittest.main(verbosity=2)
