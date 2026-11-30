## 用筆記本把問題和證據放在一起

Jupyter 的**筆記本**把文字、程式和輸出放在同一份檔案。每一段叫一個**格子**（cell）。文字格記「換到 0.2 版後，橘子橋附近還常死人嗎？」程式格依序讀紀錄、清理、算熱點，最後用文字記下看到了什麼。

執行程式的背景工作叫**核心**（kernel）。evcxr 提供可在 Jupyter 裡執行 Rust 的核心。它會保留先前格子建立的變數，所以後面的格子可以用前面的結果。

> ⚠️ 直覺陷阱
>
> 改資料格後，舊的輸出仍顯示原本的數字。重新執行舊資料所影響的格子，輸出才會更新。交付前從空狀態全跑一次，才能確認檔案記下的順序足夠。

---

## 安裝核心並重跑一次

從 [Jupyter 安裝說明](https://jupyter.org/install) 安裝 Notebook，確認終端機找得到 `jupyter`。如果用 rustup 管理 Rust，依序在終端機執行以下指令。第一行裝 Rust 標準函式庫原始碼，後兩行先裝 evcxr 的 Jupyter 核心，再讓 Jupyter 認得它。

```text
rustup component add rust-src
cargo install --locked evcxr_jupyter
evcxr_jupyter --install
```

在放筆記本與測試資料的目錄執行 `jupyter notebook`，在瀏覽器開啟一份新的 Rust 筆記本。若清單沒出現 Rust，可用 `jupyter kernelspec list` 確認是否註冊在目前的 Jupyter 環境，再查 [evcxr 安裝說明](https://github.com/evcxr/evcxr/blob/main/evcxr_jupyter/README.md)。

---

## 看看舊輸出怎麼留下來

先用文字格寫問題和所用的版本。接著開兩個程式格。第 1 格輸入 `let deaths = [1, 4, 2, 0];`，第 2 格輸入 `println!("{}", deaths.iter().sum::<i32>());`。每格按 **Shift+Enter** 執行，第 2 格會印出 7。

把第 1 格改成 `let deaths = [1, 2, 2, 0];` 並執行。看看第 2 格下面的 7，再執行第 2 格核對新總數 5。從選單選擇重新啟動核心並執行所有格子（Restart Kernel and Run All Cells），也應得到 5。如果第 2 格跑在第 1 格之前，乾淨的核心還沒有 `deaths`，會報錯。

在 Ferris Step 也可以先按 **Ctrl+R**，看一個相同順序的單檔版本。

```rust
fn main() {
    let deaths = [1, 2, 2, 0];
    let total = deaths.iter().sum::<i32>();
    println!("死亡總數 {total}");
}
```

用前幾課的樣本換下這兩格，依序放載入與清理的筆數、熱點圖、同版本的分組比較與觀察。保留資料檔的相對路徑與版本。把常用計算放回 Cargo 專案的函式中，用 `cargo test` 核對空資料和手算結果。筆記本用同一份樣本核對輸出，並留下重啟後全跑的步驟。

---

## 自己試試

起始程式提供三個步驟。 `read` 從小 CSV 取得數字，`clean` 跳過缺值並保留每個編號的第一筆完整紀錄，`report` 交出完整筆數與死亡總數。完成 `analyze`，把三步串成一次呼叫，且每次都從傳入的原始文字重做。按 **Ctrl+R** 檢查。

```exercise
use std::collections::HashSet;

fn read(input: &str) -> Vec<(u32, Option<u32>)> {
    input.lines().skip(1).map(|line| {
        let (id, deaths) = line.split_once(',').unwrap();
        (id.parse().unwrap(), deaths.parse().ok())
    }).collect()
}

fn clean(rows: Vec<(u32, Option<u32>)>) -> Vec<u32> {
    let mut seen = HashSet::new();
    rows.into_iter().filter_map(|(id, deaths)| {
        let deaths = deaths?;
        if seen.insert(id) { Some(deaths) } else { None }
    }).collect()
}

fn report(deaths: &[u32]) -> (usize, u32) {
    (deaths.len(), deaths.iter().sum())
}

fn analyze(input: &str) -> (usize, u32) {
    todo!()
}
```

```check
fn main() {
    let bath = "id,deaths\n1,\n2,0\n1,3\n1,8";
    let grove = "id,deaths\n1,7\n3,2";
    assert_eq!(analyze(bath), (2, 3));
    assert_eq!(analyze(grove), (2, 9));
    assert_eq!(analyze("id,deaths"), (0, 0));
    assert_eq!(analyze(bath), (2, 3));
}
```

```solution
use std::collections::HashSet;

fn read(input: &str) -> Vec<(u32, Option<u32>)> {
    input.lines().skip(1).map(|line| {
        let (id, deaths) = line.split_once(',').unwrap();
        (id.parse().unwrap(), deaths.parse().ok())
    }).collect()
}

fn clean(rows: Vec<(u32, Option<u32>)>) -> Vec<u32> {
    let mut seen = HashSet::new();
    rows.into_iter().filter_map(|(id, deaths)| {
        let deaths = deaths?;
        if seen.insert(id) { Some(deaths) } else { None }
    }).collect()
}

fn report(deaths: &[u32]) -> (usize, u32) {
    (deaths.len(), deaths.iter().sum())
}

fn analyze(input: &str) -> (usize, u32) {
    let rows = read(input);
    let deaths = clean(rows);
    report(&deaths)
}
```
