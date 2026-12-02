![](<https://github.com/OpenCppCoverage/OpenCppCoverage/workflows/Unit%20tests/badge.svg>)

# OpenCppCoverage

OpenCppCoverage is an open source code coverage tool for C++ under Windows.

The main usage is for unit testing coverage, but you can also use it to know the executed lines in a program for debugging purpose.

---

## Project status: archived and no longer maintained

This project is no longer actively maintained.

I stopped active development and maintenance approximately seven years ago after moving away from C++ in my professional work. At first, I expected this to be temporary, but I am now formally retiring the project.

The existing source code and releases will remain available for historical use. However:

* no further releases, bug fixes, or compatibility updates are planned;
* issues and pull requests will not be reviewed;
* support questions may not receive a response;
* security fixes should not be expected;
* users should evaluate the software carefully before continuing to depend on it.

Forks and independent continuation of the project are welcome, subject to the existing licence.

### Community-maintained forks

**There is currently no designated successor or recommended fork.**

The following independent fork has been brought to my attention:

[bmarques1995/OpenCppCoverage](https://github.com/bmarques1995/OpenCppCoverage)

**Note: I have not reviewed or tested this fork.**

If you actively maintain a fork of this project and would like it to be considered for inclusion here, please contact me through OpenCppCoverage@gmail.com.

I intend to link from this page to the most active community-maintained fork I am aware of. The selected fork may change over time as development activity changes.

Any fork listed here is maintained independently. Its inclusion does not constitute a transfer of ownership, and I cannot provide support or guarantees for it.

### Existing issues and pull requests

Existing issues and pull requests have been closed as part of retiring the project.

Their closure does not necessarily mean that an issue was resolved, that a proposed change was rejected, or that the contribution lacked value. It only means that the original repository is no longer being maintained.

The history and discussion will remain available for reference.

### Licence

The project remains available under the terms described in the [LICENSE](LICENSE) file.

Archiving the project does not change its licence. You may use, modify, fork, and redistribute the code according to those terms.

### Thank you

Thank you to everyone who used the project, reported issues, contributed code or documentation, reviewed changes, answered questions, or otherwise helped improve it.

Maintaining this project and working with its community was a valuable experience. I am grateful for all the time and effort contributed over the years.

---

## Features:

- **Visual Studio support**: Support compiler with program database file (.pdb).
- **Non intrusive**: Just run your program with OpenCppCoverage, no need to recompile your application.
- **HTML reporting**
- **Line coverage**.
- **Run as Visual Studio Plugin**: See [here](https://github.com/OpenCppCoverage/OpenCppCoveragePlugin) for more information.
- **Jenkins support**: See [here](https://github.com/OpenCppCoverage/OpenCppCoverage/wiki/Jenkins) for more information.
- **Support optimized build**.
- **Exclude a line based on a regular expression**.
- **Child processes coverage**.
- **Coverage aggregation**: Run several code coverages and merge them into a single report.
- **Function-level exclusion**: Exclude whole functions with `--excluded_functions`, removing them from both instrumentation and the report.
- **Modern HTML report**: Self-contained pages with an inline SVG coverage donut, summary card and per-item coverage bars.

## Requirements

- Windows Vista or higher.
- Microsoft Visual Studio 2008 or higher all editions **including Express edition**. It should also work with previous version of Visual Studio.

## Download

OpenCppCoverage can be downloaded from [here](../../releases).

## Usage

You can simply run the following command:

``OpenCppCoverage.exe --sources MySourcePath* -- YourProgram.exe arg1 arg2``

For example, *MySourcePath* can be *MyProject*, if your sources are located in *C:\Dev\MyProject*.

See [Getting Started](https://github.com/OpenCppCoverage/OpenCppCoverage/wiki) for more information about the usage.
You can also have a look at [Command-line reference](https://github.com/OpenCppCoverage/OpenCppCoverage/wiki/Command-line-reference).

## Function-level exclusion

`--excluded_functions` removes every line of the matching functions from the coverage run. Matching functions are skipped during instrumentation, so they do not appear in the report and their lines do not count in the coverage denominator.

Format:

```
--excluded_functions "<filePattern>?<functionPattern>"
```

`<filePattern>` is optional. When it is omitted, the rule applies to every source file selected by `--sources`. Both parts accept the same `*` wildcards as `--sources`, and matching is case-insensitive. The function part is matched against the undecorated function name (for example `Sample::CBiz::Run(void)`) and must match the whole name, so `Run` does not hide `RunWithLog`; add a trailing `*` when prefix matching is wanted. `(void)` and `()` are interchangeable, and the unqualified name is accepted (`Run` also matches `Sample::CBiz::Run(void)`).

The option can be repeated; rules are combined with OR.

Exclude a function in one file only:

```
OpenCppCoverage.exe --sources C:\src* --excluded_functions "*Biz.cpp?*DebugDump*" -- YourProgram.exe
```

Exclude a function in every source file:

```
OpenCppCoverage.exe --sources C:\src* --excluded_functions "*DebugDump*" -- YourProgram.exe
```

Combine several rules:

```
OpenCppCoverage.exe --sources C:\src* --excluded_functions "*Biz.cpp?*DebugDump*" --excluded_functions "*Queue<int>::Drain*" -- YourProgram.exe
```

## HTML report

`--export_type html:<folder>` now generates a self-contained report: an inline SVG donut and summary card show covered, uncovered and total lines, each item has a coverage bar, and source pages embed the syntax-highlighting CSS/JS. The report no longer depends on RGraph, jQuery or externally loaded prettify files.

## Continue

我打算继续开发这个项目，由于很多windows平台上的c++项目缺少开源的覆盖率分析工具，在AI时代，代码的生成速度提高了数百倍，开发已经不再是最重要的工作 ，反而是测试和验证变得更重要更需要人去把关。

经过我的测试发现这个项目还存在许多问题，很容易导致进程出现崩溃，针对于我目前的项目我已经做了一些修复。
