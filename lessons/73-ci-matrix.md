## 讓三台機器各做一份檢查

每次提交修改，都可以讓 GitHub Actions 自動編譯和測試。這種反覆驗證變更的做法叫**持續整合**（CI）。一份**工作流程**列出什麼時候開始、要做哪些事。流程裡的**工作**由一台執行機來做，工作中的**步驟**通常從上到下執行。

**矩陣**是一張工作組合表。每一列給出一個系統和對應的檔名，GitHub 會用同一組步驟開出三份工作。每份工作最後把可下載的結果留在該次執行的頁面，稱為**成品**（artifact）。

> ⚠️ 直覺陷阱
>
> 測試全綠，只代表測試步驟回報通過。如果後面的打包找不到地圖，或上傳步驟失敗，測試者仍拿不到該平台的成品。

[GitHub Actions 矩陣](https://docs.github.com/en/actions/how-tos/write-workflows/choose-what-workflows-do/run-job-variations)

---

## 讀一份三平台工作流程

GitHub 用 **YAML** 讀工作流程。縮排表示哪些設定屬於同一層，每列開頭的短橫線表示清單中的一項。`runs-on` 依矩陣選執行機，`uses` 呼叫現成動作，`run` 執行終端機命令。表達式 `${{ matrix.os }}` 在不同工作會換成那一列的系統名稱。`fail-fast: false` 讓其他列在一列失敗後繼續跑。

以下文字可放在你自己的遊戲專案的 `.github/workflows/check-game.yml`。假設 Cargo 專案的執行檔叫 `capybara_game`，已有提交的 `Cargo.lock`，專案根目錄備妥第 71–72 課的檔案。建置前固定用 stable Rust，測試只測遊戲規則，開視窗的驗收另做。把 `VERSION` 設成這次交付的版本。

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

`tar -czf` 會把準備好的內容收進一個壓縮檔。`--locked` 要求 Cargo 沿用已記下的套件版本。每列上傳自己的測試包，正式發佈則在對應平台接上第 72 課的打包、簽章與公證流程。

[工作流程語法](https://docs.github.com/en/actions/reference/workflows-and-actions/workflow-syntax) · [成品上傳](https://github.com/actions/upload-artifact/tree/v4) · [macroquad 的 Linux 相依套件](https://github.com/not-fl3/macroquad#linux)

---

## 從結果找第一個失敗的步驟

| 工作 | 編譯 | 規則測試 | 打包 | 上傳 |
| --- | --- | --- | --- | --- |
| Linux | 通過 | 通過 | 通過 | 通過 |
| macOS | 通過 | 失敗 | 略過 | 略過 |
| Windows | 通過 | 通過 | 通過 | 失敗 |

在這次紀錄裡，macOS 先查哪一項規則測試失敗。Windows 則先看上傳步驟的訊息和檔案位置。Linux 可以下載到測試包。三列都完成後，仍要在各系統開窗玩一次，確認畫面、輸入和存讀結果。

把每列改用「成功或失敗」表示。前面已失敗時，後面略過的步驟也標成 `false`。按 **Ctrl+R** 看程式如何找出每列第一項未通過的步驟。

```rust
fn main() {
    let steps = ["編譯", "規則測試", "打包", "上傳"];
    let jobs = [
        ("Linux", [true, true, true, true]),
        ("macOS", [true, false, false, false]),
        ("Windows", [true, true, true, false]),
    ];

    for (system, result) in jobs {
        let first_problem = result.iter().position(|&passed| !passed);
        match first_problem {
            Some(index) => println!("{system} 先查{}", steps[index]),
            None => println!("{system} 可以下載測試包"),
        }
    }
}
```

`position` 傳回第一個符合條件的索引。這裡用它找到第一個 `false`，再用同一個索引找步驟名稱。

---

## 自己試試

`ready` 要判斷這一輪是否已備好三平台的測試包。每個平台正好要有一列，每列的編譯、測試、打包和上傳都要通過，成品檔名也須存在且非空。重複平台、漏列或少任何一步都回傳 `false`。按 **Ctrl+R** 檢查。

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
