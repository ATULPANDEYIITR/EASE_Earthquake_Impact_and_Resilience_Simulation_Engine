import os
import pathlib
import stat
import subprocess
import tempfile
import zipfile


ROOT = pathlib.Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"


def main():
    archives = sorted(BUILD.glob("*.zip"))
    if len(archives) != 1:
        raise SystemExit(f"Expected exactly one ZIP package in {BUILD}, found {len(archives)}")

    archive = archives[0]
    with zipfile.ZipFile(archive) as package:
        entries = package.infolist()
        binary_entries = [
            entry for entry in entries
            if pathlib.PurePosixPath(entry.filename).name in {"ease", "ease.exe"}
            and "bin" in pathlib.PurePosixPath(entry.filename).parts[:-1]
        ]
        if len(binary_entries) != 1:
            raise SystemExit(
                f"Expected one executable under bin/ in {archive.name}, found {len(binary_entries)}"
            )
        packaged_docs = {
            pathlib.PurePosixPath(entry.filename).name for entry in entries
        }
        required_docs = {"README.md", "SENSITIVITY_ANALYSIS.md"}
        missing_docs = required_docs - packaged_docs
        if missing_docs:
            raise SystemExit(
                f"Required documentation is missing from {archive.name}: "
                f"{', '.join(sorted(missing_docs))}"
            )

        binary_entry = binary_entries[0]
        with tempfile.TemporaryDirectory(prefix="ease-package-smoke-") as directory:
            package.extractall(directory)
            binary_path = pathlib.Path(directory).joinpath(
                *pathlib.PurePosixPath(binary_entry.filename).parts
            )
            if not binary_path.is_file():
                raise SystemExit(f"Packaged executable was not extracted: {binary_path}")

            if os.name != "nt":
                archived_mode = (binary_entry.external_attr >> 16) & 0o777
                if not archived_mode & stat.S_IXUSR:
                    raise SystemExit("The packaged executable is missing its Unix execute bit")
                binary_path.chmod(binary_path.stat().st_mode | stat.S_IXUSR)

            result = subprocess.run(
                [str(binary_path), "--version"],
                check=False,
                capture_output=True,
                text=True,
            )
            if result.returncode != 0 or result.stdout.strip() != "EASE 1.0.0":
                raise SystemExit(
                    "Packaged executable smoke test failed: "
                    f"exit={result.returncode}, stdout={result.stdout!r}, stderr={result.stderr!r}"
                )

    print(f"Package smoke test passed: {archive.name}")


if __name__ == "__main__":
    main()
