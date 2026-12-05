### Test Configuration Root Folder

This folder contains:
* Master test list files (`.cetl`), which define a sequence of test files to execute in a batch.
* The **`Tests`** folder, which contains individual test configurations. See [`Tests/README.md`](Tests/README.md) for details.

In addition, log files for completed test lists (`.cetl`) are written here with the `.log` extension (ignored by Git via the root `.gitignore`). Log files for completed test files (`.cet`) are written individually in the folder where each file resides, with the `.log` extension appended.
