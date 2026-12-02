## 先選可隨遊戲交付的字型

**字型**是一套文字外觀，**字形**是其中某個字的圖樣。存進對話的「龜」是字元，字型提供它在畫面上長什麼樣。卡比巴拉的對話、武器名「橘之鏢」以及「重生倒數：3 秒！」都要看得清楚。

先列出遊戲實際會顯示的字，連數字和全形標點一起列。開發時可用 Noto Sans CJK TC 的 Regular 字重。這個版本採用 SIL Open Font License 1.1，允許和遊戲一起發佈，也要求保留版權聲明與授權文字。把下載附帶的原文留在 `OFL.txt`，一起交付。

> ⚠️ 直覺陷阱
>
> 能畫出「HP 10」只驗到了英文字母和數字。中文出現方框、空白或替代字形時，可能是字型沒收錄那些字。若整個字型載入失敗，要先查檔案和格式。

[下載臺灣繁體中文版本](https://github.com/notofonts/noto-cjk/tree/main/Sans#downloading-noto-sans-cjk) · [字型授權原文](https://github.com/notofonts/noto-cjk/blob/main/Sans/LICENSE)

---

## 把字型放進遊戲程式

這段程式要在自己的 macroquad 專案中試。把下載的 `NotoSansCJKtc-Regular.otf` 放進專案根目錄下的 `assets/fonts/`，授權放在 `licenses/OFL.txt`。如果用第 69 課的專案做試驗，可以先把原本的 `main.rs` 留一份副本。

`include_bytes!` 在編譯時把指定檔案的內容帶進程式。路徑從寫下這個巨集的原始碼檔案算起，因此從 `src/main.rs` 出發要用 `../` 回到專案根目錄。這樣玩家從別的工作目錄開遊戲時，仍帶著同一份字型。缺檔會在編譯時報錯，檔案存在但格式無法讀取則會在載入時回傳錯誤。

```text
use macroquad::prelude::*;

#[macroquad::main("Capybara Font Check")]
async fn main() {
    let bytes = include_bytes!("../assets/fonts/NotoSansCJKtc-Regular.otf");
    let font = load_ttf_font_from_bytes(bytes);
    if let Err(error) = &font {
        eprintln!("字型載入失敗：{error:?}");
    }

    loop {
        clear_background(SKYBLUE);
        match &font {
            Ok(font) => {
                draw_text_ex("卡比巴拉拿起橘之鏢！", 20.0, 42.0, TextParams {
                    font: Some(font),
                    font_size: 24,
                    color: BLACK,
                    ..Default::default()
                });
                draw_text_ex("溫泉旗已啟用。重生倒數：3 秒！", 20.0, 76.0, TextParams {
                    font: Some(font),
                    font_size: 24,
                    color: BLACK,
                    ..Default::default()
                });
            }
            Err(_) => {
                draw_text("Could not load game font.", 20.0, 42.0, 24.0, MAROON);
            }
        }
        next_frame().await;
    }
}
```

`load_ttf_font_from_bytes` 把檔案內容交給 macroquad 載入。每次用 `draw_text_ex` 畫中文字，透過 `TextParams` 指定已載入的字型與大小。載入失敗時用內建字型畫出簡短英文提示，也把詳細錯誤寫到終端機。

在 Linux、macOS、Windows 都試真實對話。縮到遊戲允許的最小視窗，確認字沒有互相擠壓，行尾和標點也沒有被切掉。第 66 課的小圖可以繼續整數倍放大，對話則可在放大之後直接畫到視窗上，保留足夠大的字。

[macroquad 字型載入函式](https://docs.rs/macroquad/0.4.16/macroquad/text/fn.load_ttf_font_from_bytes.html)

---

## 把遊戲實際用到的字列出來

`chars()` 逐個取出字元。`BTreeSet` 是會排序又會去掉重複值的集合。把兩條要驗收的文字放進去，按 **Ctrl+R** 看要檢查的字元。保留數字和標點，略過空白。

```rust
use std::collections::BTreeSet;

fn main() {
    let lines = ["橘之鏢 1 把", "重生倒數：3 秒！"];
    let mut needed = BTreeSet::new();
    for line in lines {
        for ch in line.chars() {
            if !ch.is_whitespace() {
                needed.insert(ch);
            }
        }
    }
    println!("要檢查的字元：{needed:?}");
}
```

---

## 自己試試

`font_ready` 檢查建置清單是否同時有指定字型和授權檔。檔名完整相同才算通過。清單裡可以有別的檔案。

`missing_chars` 會收到遊戲中用到的一句話和一份**模擬**字形清單。回傳句子中缺的字元，照第一次出現的順序列，每個只留一次。空白字元可以用 `is_whitespace()` 略過。這個檢查練的是比對清單，真實字型還要到遊戲畫面確認。按 **Ctrl+R** 檢查。

```exercise
fn font_ready(files: &[&str]) -> bool {
    todo!()
}

fn missing_chars(text: &str, covered: &[char]) -> Vec<char> {
    todo!()
}
```

```check
fn main() {
    let font = "assets/fonts/NotoSansCJKtc-Regular.otf";
    let license = "licenses/OFL.txt";
    assert!(font_ready(&[license, "assets/hero.png", font]));
    assert!(!font_ready(&[font]));
    assert!(!font_ready(&[license]));
    assert!(!font_ready(&[font, "licenses/OFL.txt.bak"]));
    assert_eq!(missing_chars("橘之鏢 3！橘橘\n", &['之', '鏢', '3']), vec!['橘', '！']);
    assert_eq!(missing_chars("旗\t 1", &['旗', '1']), Vec::<char>::new());
    assert_eq!(missing_chars("光、磁、光", &[]), vec!['光', '、', '磁']);
}
```

```solution
fn font_ready(files: &[&str]) -> bool {
    files.contains(&"assets/fonts/NotoSansCJKtc-Regular.otf")
        && files.contains(&"licenses/OFL.txt")
}

fn missing_chars(text: &str, covered: &[char]) -> Vec<char> {
    let mut missing = Vec::new();
    for ch in text.chars() {
        if !ch.is_whitespace() && !covered.contains(&ch) && !missing.contains(&ch) {
            missing.push(ch);
        }
    }
    missing
}
```
