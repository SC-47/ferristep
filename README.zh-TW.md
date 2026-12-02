![Ferris Step 第 55 課：橘之鏢保留 +8 攻擊、外觀換成甘蔗劍的幻化範例與 83 課目錄](docs/screenshot.zh-TW.png)

[English](README.md) | 繁體中文

# Ferris Step

*Every step forges a Rustacean.*

Ferris Step 是給從未寫過程式的讀者使用的 Rust 課程。全套 83 課（00–82）都有繁體中文，也都有英文版。第一部從安排自己橫向捲軸冒險遊戲的開場開始，到計算血量、傷害和升級所需經驗，並練習讀懂錯誤訊息。第二部追蹤卡比巴拉的裝備如何在商店、背包與角色之間交接，並用圖解認識記憶體、所有權和借用。第三部用結構、列舉和集合把角色、裝備與技能接起來，讓卡比巴拉復活後保留原先的配置。第四部從裝備配對、股價和關卡門檻練習拆解題目、估算步數和暫存空間，並把做法用到 LeetCode 題目。第八部可以選擇做出可玩的橫向捲軸關卡，或練習分析遊玩紀錄與虛構股價。教材、圖解、範例及測驗均隨單一執行檔提供，可離線閱讀。

讀到範例時，可以先預測結果，再按 **Ctrl+R** 用本機的 Rust 編譯器核對。標有「預期編譯失敗」的範例會顯示原始診斷，方便從行號找到相關程式。每課三到五題，可重試，全數答對即在目錄打勾。重開會回到上次閱讀或作答的位置。若上次讀到已退役的課，更新後會從第 00 課開啟，仍在目錄裡的答題和練習進度會保留。

原創教材採用 Brown 實驗版 Rust Book 的教學方法，包括讀／寫／擁有權限、記憶體圖與預測編譯結果。[Brown 的教學設計說明](https://rust-book.cs.brown.edu/)

應用程式跟隨 Omarchy 的語言、佈景與文字大小。選擇繁體中文時顯示原版教材，其餘語言設定優先使用英文，缺少英文檔案時顯示繁體中文。切換語言時會保留閱讀位置、測驗答案和練習草稿。

## 建置與安裝

需要支援 C++20 的編譯器、CMake、Qt 6（含 Qt Quick Controls、Network 及 D-Bus）、中文字型，以及用於執行範例與測試的 Rust 工具鏈。

```sh
bin/build
bin/test
cmake --install build --prefix ~/.local
```

安裝後在 Omarchy 的應用程式啟動器搜尋 **Ferris Step**。學習記錄以 JSON 原子寫入 `~/.local/share/ferristep/progress.json`，若設定 `XDG_DATA_HOME` 則跟隨該位置。單檔範例在獨立暫存目錄中以 Rust 2021 edition 編譯，先尋找 `~/.cargo/bin/rustc`，再查詢 `PATH`。

## 鍵盤操作

| 按鍵 | 操作 |
| --- | --- |
| J／↓、K／↑ | 下一課、上一課 |
| N、P | 本課的下一頁、上一頁，含測驗題目 |
| PgDn、PgUp | 向下、向上捲動內文 |
| 1–4 | 選擇答案 |
| Space | 翻頁、確認答案、重試或繼續 |
| Ctrl+R | 編譯並執行本頁範例、查看預期的編譯錯誤，或執行並檢查練習 |
| Ctrl+C | 複製選取的文字 |
| ?、Esc | 切換、關閉快捷鍵說明 |
| Q | 離開 |

可拖曳或雙擊選取教材內文、程式碼、範例輸出及測驗文字，再按 **Ctrl+C** 或從右鍵選單選擇「複製」。程式碼會以純文字複製，單擊測驗選項仍可選擇答案。

## 編輯教材

課程順序與標題列在 [lessons/index.json](lessons/index.json)。每個 `id` 對應同名的 Markdown 與 JSON 檔，新增或編修後執行 `bin/test`，再重新安裝即可。

- Markdown 的每一頁以二級標題開頭，分頁線為獨立一行的 `---`。每頁可有一段完整的 Rust 程式，程式碼圍欄標記為 `rust` 或 `should_fail`。C# 與 JavaScript 對照用 `csharp`、`javascript` 圍欄，只供閱讀。記憶體圖可使用 `text` 圍欄，也可以直接寫 Markdown 表格。
- 「自己試試」頁可用一組練習取代 `rust` 或 `should_fail` 範例。先用 Markdown 寫題目，再依序放三個程式碼圍欄。
  - `exercise` 是編輯器顯示的起始程式，未完成處通常用 `todo!()`。
  - `check` 是隱藏的檢查程式。寫一個 `fn main()`，用 `assert_eq!` 或 `assert!` 驗證結果。按 Ctrl+R 時，檢查程式會接在讀者的程式後面一同編譯執行。
  - `solution` 是與起始程式同樣形式的參考解答。讀者執行過一次後，才能按「看解答」顯示。
- 範例與練習執行後，程式會在原始英文輸出上方自動解說常見的編譯警告、錯誤及執行中止原因。原始輸出保留對齊與空白，可橫向捲動和複製。
- 測驗 JSON 是三到五個題目組成的陣列。每題有 `prompt`、二到四個 `options`、從零算起的正解索引 `correct` 與作答後顯示的 `explanation`。存檔以題幹與選項文字辨識答案，調換選項順序仍能辨認既有進度。
- C++ 後端、QML 元件與介面字串目錄在 [src/](src/)。[tests/](tests/) 會讀取嵌入的整套教材、檢查評分與存檔、驅動真實視窗，並編譯每個範例、執行每個預期成功的程式。每道練習的解答必須通過檢查，起始程式則必須編譯失敗或在執行時觸發 panic。

### 多檔 Cargo 專案

每頁可放一個 `cargo`、`cargo should_fail` 或 `cargo window` 範例，或一組 Cargo 練習。在圍欄內用獨立一行的 `// file: 相對路徑` 開始每個檔案，標記行本身不會寫入檔案。路徑從專案根目錄算起，每段以英文字母、數字或底線開頭，可再使用句點或連字號。主圍欄需包含根目錄的 `Cargo.toml`。

````markdown
```cargo
// file: Cargo.toml
[package]
name = "hello_steps"
version = "0.1.0"
edition = "2021"
// file: src/main.rs
mod greeting;

fn main() {
    println!("{}", greeting::HELLO);
}
// file: src/greeting.rs
pub const HELLO: &str = "Hello, Cargo!";
```
````

- `cargo` 與 `cargo should_fail` 都執行 `cargo run`。使用 `cargo should_fail` 時，範例必須觸發 Rust 編譯診斷。
- `cargo window` 適用於開視窗的範例。應用程式用 `cargo run` 啟動，執行期間持續顯示輸出。可關閉遊戲視窗，或按閱讀區上方的「停止」。教材檢查只用 `cargo build` 編譯這類範例。
- Cargo 練習依序使用 `cargo exercise`、`cargo check`、`cargo solution`。起始圍欄放 `Cargo.toml` 和專案檔案。檢查圍欄加入新的檔案，例如 `tests/steps.rs`，不得覆蓋起始檔案。解答圍欄填入一個或多個起始檔案的完整解答。列在解答圍欄的檔案可以編輯，其餘起始檔案可切換閱讀。第一次檢查後可揭開目前檔案的解答。
- 「執行測試」或 Ctrl+R 會把草稿與隱藏檢查寫入專案，再執行 `cargo test`。測試通過時記錄進度，輸出導讀會列出通過與失敗的數量，以及失敗的測試名稱。
- 專案放在 Ferris Step 資料目錄的 `cargo/projects/`，共用 `cargo/target/`。Cargo 會依 `Cargo.toml` 和隨附的 `Cargo.lock` 解析套件，並重用本機快取。首次執行可能需要網路，下載失敗時應用程式會提示確認連線後重試。
- `bin/test` 預設以離線模式檢查教材中的 Cargo 專案，包含預期編譯失敗的範例，以及練習的起始程式和解答。有 crates.io 或 Git 相依套件的專案需要用 `FERRISTEP_ONLINE_TESTS=1 bin/test` 驗證。完整示例在 [測試 fixture](tests/fixtures/cargo/cargo-demo.md)。
