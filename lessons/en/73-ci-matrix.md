## Let three machines each run a check

Every time you push a change, GitHub Actions can build and test it automatically. Checking changes over and over like this is called **continuous integration** (CI). A **workflow** lists when to start and what to do. A **job** in the workflow runs on one machine, and the **steps** in a job usually run from top to bottom.

A **matrix** is a table of job combinations. Each row gives a system and its matching file name, and GitHub starts three jobs with the same steps. At the end, each job leaves a downloadable result on that run's page, called an **artifact**.

> ⚠️ Intuition trap
>
> All-green tests only mean the test step reported a pass. If packaging later can't find the map, or the upload step fails, testers still can't get that platform's artifact.

[GitHub Actions matrix](https://docs.github.com/en/actions/how-tos/write-workflows/choose-what-workflows-do/run-job-variations)

---

## Read a three-platform workflow

GitHub reads workflows as **YAML**. Indentation shows which settings belong together, and a dash at the start of a line marks one item in a list. `runs-on` picks the machine from the matrix, `uses` calls a ready-made action, and `run` executes terminal commands. The expression `${{ matrix.os }}` is replaced by that row's system name in each job. `fail-fast: false` lets the other rows keep running after one row fails.

Put the text below in `.github/workflows/check-game.yml` in your own game project. It assumes the Cargo project's executable is called `capybara_game`, a `Cargo.lock` is committed, and the project root has the files from lessons 71–72. Before building, it pins stable Rust. The tests only cover game rules, and opening a window gets its own check. Set `VERSION` to the version you're shipping.

```text
name: Check Hot Spring Trail
on: [push, pull_request]
permissions:
  contents: read
env:
  VERSION: 0.1.0
jobs:
  check:
    strategy:
      fail-fast: false
      matrix:
        include:
          - runner: ubuntu-latest
            os: linux
            program: capybara_game
          - runner: macos-latest
            os: macos
            program: capybara_game
          - runner: windows-latest
            os: windows
            program: capybara_game.exe
    runs-on: ${{ matrix.runner }}
    defaults:
      run:
        shell: bash
    steps:
      - uses: actions/checkout@v4
      - name: Install Linux build dependencies
        if: runner.os == 'Linux'
        run: |
          sudo apt-get update
          sudo apt-get install -y pkg-config libx11-dev libxi-dev libgl1-mesa-dev libasound2-dev
      - name: Build
        run: |
          rustup toolchain install stable
          cargo +stable build --release --locked
      - name: Test rules
        run: cargo +stable test --locked
      - name: Package test build
        env:
          OS_NAME: ${{ matrix.os }}
          PROGRAM: ${{ matrix.program }}
          ARCH: ${{ runner.arch }}
        run: |
          case "$ARCH" in
            X64) arch=x86_64 ;;
            ARM64) arch=arm64 ;;
            *) echo "Unsupported architecture: $ARCH"; exit 1 ;;
          esac
          mkdir -p dist/stage/assets dist/stage/licenses
          cp "target/release/$PROGRAM" dist/stage/
          cp assets/hero.png assets/hot-spring.map dist/stage/assets/
          cp licenses/OFL.txt dist/stage/licenses/
          cp README.txt dist/stage/
          tar -czf "dist/hot-spring-$VERSION-$OS_NAME-$arch.tar.gz" -C dist/stage .
      - name: Upload test build
        uses: actions/upload-artifact@v4
        with:
          name: hot-spring-${{ matrix.os }}-${{ runner.arch }}
          path: dist/*.tar.gz
          if-no-files-found: error
```

`tar -czf` packs the prepared contents into one archive. `--locked` makes Cargo stick to the package versions already recorded. Each row uploads its own test package. For a real release, hook in lesson 72's packaging, signing, and notarization on the matching platform.

[Workflow syntax](https://docs.github.com/en/actions/reference/workflows-and-actions/workflow-syntax) · [Uploading artifacts](https://github.com/actions/upload-artifact/tree/v4) · [macroquad's Linux dependencies](https://github.com/not-fl3/macroquad#linux)

---

## Find the first failing step in the results

| Job | Build | Rule tests | Package | Upload |
| --- | --- | --- | --- | --- |
| Linux | Passed | Passed | Passed | Passed |
| macOS | Passed | Failed | Skipped | Skipped |
| Windows | Passed | Passed | Passed | Failed |

In this run, start with macOS by finding which rule test failed. For Windows, look at the upload step's message and the file location first. Linux has a test package you can download. Even when all three rows finish, still open the game window on each system once to check the screen, input, and saving and loading.

Now describe each row as success or failure. When an earlier step failed, the later skipped steps are marked `false` too. Press **Ctrl+R** to see how the program finds the first step that didn't pass in each row.

```rust
fn main() {
    let steps = ["Build", "Rule tests", "Package", "Upload"];
    let jobs = [
        ("Linux", [true, true, true, true]),
        ("macOS", [true, false, false, false]),
        ("Windows", [true, true, true, false]),
    ];

    for (system, result) in jobs {
        let first_problem = result.iter().position(|&passed| !passed);
        match first_problem {
            Some(index) => println!("{system}: check {} first", steps[index]),
            None => println!("{system}: test package ready to download"),
        }
    }
}
```

`position` returns the index of the first item that matches. Here it finds the first `false`, and then the same index gives the step name.

---

## Try it yourself

`ready` decides whether this round has test packages ready for all three platforms. Each platform needs exactly one row, and every row's build, test, package, and upload must pass. The artifact name must also exist and not be empty. A duplicate platform, a missing row, or any missing step returns `false`. Press **Ctrl+R** to check.

```exercise
#[derive(Clone, Copy, PartialEq, Eq)]
enum System { Linux, Mac, Windows }

#[derive(Clone, Copy)]
struct Job<'a> {
    system: System,
    built: bool,
    tested: bool,
    packed: bool,
    uploaded: bool,
    artifact: Option<&'a str>,
}

fn ready(jobs: &[Job<'_>]) -> bool {
    todo!()
}
```

```check
fn main() {
    use System::*;
    let linux = Job { system: Linux, built: true, tested: true, packed: true,
                      uploaded: true, artifact: Some("hot-spring-linux.tar.gz") };
    let mac = Job { system: Mac, artifact: Some("hot-spring-macos.tar.gz"), ..linux };
    let win = Job { system: Windows, artifact: Some("hot-spring-windows.tar.gz"), ..linux };

    assert!(ready(&[win, linux, mac]));
    assert!(!ready(&[linux, mac]));
    assert!(!ready(&[linux, mac, mac]));
    assert!(!ready(&[linux, mac, win, win]));
    assert!(!ready(&[Job { built: false, ..linux }, mac, win]));
    assert!(!ready(&[linux, Job { tested: false, ..mac }, win]));
    assert!(!ready(&[linux, mac, Job { packed: false, ..win }]));
    assert!(!ready(&[linux, mac, Job { uploaded: false, ..win }]));
    assert!(!ready(&[linux, mac, Job { artifact: None, ..win }]));
    assert!(!ready(&[linux, mac, Job { artifact: Some(""), ..win }]));
}
```

```solution
#[derive(Clone, Copy, PartialEq, Eq)]
enum System { Linux, Mac, Windows }

#[derive(Clone, Copy)]
struct Job<'a> {
    system: System,
    built: bool,
    tested: bool,
    packed: bool,
    uploaded: bool,
    artifact: Option<&'a str>,
}

fn ready(jobs: &[Job<'_>]) -> bool {
    let systems = [System::Linux, System::Mac, System::Windows];
    systems.iter().all(|system| {
        jobs.iter().filter(|job| job.system == *system).count() == 1
    }) && jobs.iter().all(|job| {
        job.built && job.tested && job.packed && job.uploaded
            && job.artifact.is_some_and(|name| !name.is_empty())
    })
}
```
