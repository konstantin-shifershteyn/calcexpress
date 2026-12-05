### Test Configurations Folder

This folder contains subfolders organized by test category. Each subfolder contains test configuration files (`.cet`) in its root and may also include optional subfolders for CE/CSE scripts under test (`.ces`), test parameter files (`.cetp`), data provider VIs (`.vi`), and any custom files or folders.

In addition, this folder includes two configuration example/template files that can be used to configure new tests:
* **`TestConfig Template.cet`** - An example/template for a test configuration file (`.cet`). This file defines the basic test conditions, such as how to run test steps, execute test scripts, control variable contexts, and handle errors. It also specifies a list of CE/CSE scripts (`.ces`) and test parameters (`.cetp`) for each.
* **`TestParams Template.cetp`** - An example/template for a test parameters file (`.cetp`). This file defines additional detailed configuration for testing, such as:
  * **Return value** - Defines the expected value a script should return.
  * **Execution Timeout** - Defines the maximum duration of a script execution.
  * **Data Providers** - Define the values to pass and/or verify between a script and the CET Framework, as well as optional VIs used to generate test data and verify script execution results.

Both of these files contain comments explaining their configuration.

A log file for each completed test file (`.cet`) is written in the folder where the file resides, with the `.log` extension appended.
