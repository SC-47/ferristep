## 借來的名稱能用到哪裡

第 10 課借看資料，第 11 課用 `&str` 借看文字。現在選擇畫面要顯示一個借來的名稱。有選外觀就借外觀名，沒選就借武器原名。兩份名稱各由原來的 `String` 保管。

參考值可以合法使用的範圍，叫作它的**生命週期**。假如畫面借了內層區塊的名稱，離開區塊後，名稱的主人已被收回。即使畫面的變數宣告得更早，也不能在外面用那個借來的名稱。

---

## 用同一個名字標出借用關係

`<'a>` 宣告一個生命週期名稱，讀作「生命週期 a」。它跟在函式名後面，就像第 52 課在函式名後宣告型別參數。`&'a str` 是在 `&` 後加上這個名稱。

函式把兩個輸入裡的借用和回傳標成同一個 `'a`。這表示回傳值可使用的範圍要落在兩份輸入都有效的範圍內。兩個 `String` 可以在不同時間建立或收回。呼叫時 Rust 會依實際借用和使用位置檢查這個條件。

```rust
fn display_name<'a>(
    original: &'a str,
    look: Option<&'a str>,
) -> &'a str {
    match look {
        Some(name) => name,
        None => original,
    }
}

fn main() {
    let original = String::from("橘之鏢");
    let look = String::from("甘蔗劍");
    println!("{}", display_name(&original, Some(&look)));
    println!("{}", display_name(&original, None));
}
```

若只有一個輸入借用，例如 `fn name(text: &str) -> &str`，Rust 可自動把回傳的借用和那個輸入連起來。這裡可能借自兩個輸入，寫出關係讓呼叫處能做檢查。

---

## 預期編譯失敗：名稱先被收回

先找出哪個右大括號收回 `look`，再按 **Ctrl+R**。導讀會指出借用那一行，原始診斷還會標記收回與後續使用的位置。

```should_fail
fn display_name<'a>(base: &'a str, look: Option<&'a str>) -> &'a str {
    match look {
        Some(name) => name,
        None => base,
    }
}

fn main() {
    let original = String::from("橘之鏢");
    let shown;
    {
        let look = String::from("甘蔗劍");
        let name: &str = &look;
        shown = display_name(&original, Some(name));
    }
    println!("{shown}");
}
```

> ⚠️ 直覺陷阱
>
> 加上 `'a` 只描述借用關係。這裡把印出名稱移進內層區塊，就能在 `look` 收回前使用它。也可以把 `look` 建在外層，讓它在印出時仍在。

---

## 自己試試

完成 `preview_name`。有選外觀就借回外觀名稱，沒有就借回武器名稱。`'a` 已宣告，請把它填到兩個輸入和回傳值的參考型別中，再補好函式內容。沿用傳進來的文字。按 **Ctrl+R** 檢查。

```exercise
fn preview_name<'a>(weapon: &str, look: Option<&str>) -> &str {
    todo!()
}
```

```check
fn main() {
    let weapon = String::from("橘之鏢");
    let look = String::from("甘蔗劍");
    let chosen: &str = preview_name(&weapon, Some(&look));
    assert_eq!(chosen, look.as_str());
    assert!(std::ptr::eq(chosen, look.as_str()));

    let fallback = preview_name(&weapon, None);
    assert_eq!(fallback, weapon.as_str());
    assert!(std::ptr::eq(fallback, weapon.as_str()));
}
```

```solution
fn preview_name<'a>(weapon: &'a str, look: Option<&'a str>) -> &'a str {
    match look {
        Some(name) => name,
        None => weapon,
    }
}
```

在自己的 Cargo 專案測試有選外觀和沒選外觀的畫面。把一個外觀名稱建在內層區塊，在區塊內完成顯示。
