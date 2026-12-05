### CalcExpress Test Framework

Includes VIs and configuration files to perform automated testing.

#### Files:
* **`Run Test File.vi`** - Executes a single test configuration file (`.cet`).
* **`Run Test List.vi`** - Executes multiple test configuration files defined in a test list file (`.cetl`).
* **`Memory Leak Test.vi`** - Continuously runs tests and monitors memory usage.

#### Subfolders:
* **`__TestConfig`** - Contains configuration files, CE/CSE scripts, data provider VIs, etc. See [`__TestConfig/README.md`](__TestConfig/README.md) for details.
* **`*.llb`** - Libraries storing the supporting subVIs.

#### Configuration file extensions:
* **`.ces`** - A script file that can be executed by the CE/CSE script engine.
* **`.cet`** - A test configuration file that defines the basic test conditions, such as how to run test steps, execute test scripts, control variable contexts, and handle errors. It also specifies a list of CE/CSE scripts (`.ces`) and test parameters (`.cetp`) for each.
* **`.cetp`** - A test parameters file that defines additional detailed configuration for testing, such as:
  * **Return value** - Defines the expected value a script should return.
  * **Execution Timeout** - Defines the maximum duration of a script execution.
  * **Data Providers** - Define the values to pass and/or verify between a script and the CET Framework, as well as optional VIs used to generate test data and verify script execution results.
* **`.cetl`** - A test list file that defines multiple test files (`.cet`) to run in a batch.
