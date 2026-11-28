## 保存文字，或借來看

卡比巴拉的裝備名稱和對話都可以用 `String` 保存。只需要看文字的函式，可以用 `&str` 接一段**借來的文字**。它記著要看哪一段。第 01 課直接寫在雙引號裡的文字本來就是 `&str`。要借看 `String` 時，也可以寫 `&name`，Rust 會在這裡把它當成 `&str` 傳入。

```rust
fn show(line: &str) {
    println!("{line}");
}

fn main() {
    let name = String::from("柳木短劍");
    let english = String::from("Wooden Sword");
    show(&name);
    show(&english);
    show("店員：要修理這把劍嗎？");
}
```

猜猜三行會依什麼順序出現。這兩個 `String` 在呼叫之後還是由原來的名字保管。

---

## 一個一個看字元

`chars()` 讓 `for` 一次取出一個 `char`，就像第 05 課一次取一個數字。Rust 的 `char` 在這裡代表一個 **Unicode 字元**。Unicode 為各地文字和符號編號，例如「劍」和 `A` 各有自己的編號。有些顯示成一個字形的文字由多個 Unicode 字元組成。

```rust
fn main() {
    let name = "劍A";
    let mut count: usize = 0;
    for letter in name.chars() {
        println!("{letter}");
        count = count + 1;
    }
    println!("{count} 個字元");
}
```

想逐個看「劍」和 `A`，就用 `chars()`。先猜只留下「劍」時迴圈會走幾輪。

---

## 一格一格看位元組

**位元組**是記憶體用來計算資料大小的單位。**編碼**規定怎麼把文字寫成一串位元組。Rust 文字用的編碼叫 **UTF-8**。如果文字只用 **ASCII** 裡的基本英文字母、數字或符號等，每個字元在 UTF-8 都用 1 個位元組。

`as_bytes()` 借看編碼後的位元組。接上 `.len()` 會得到那一整段有多少個位元組。

```rust
fn main() {
    let name = "劍A";
    let bytes = name.as_bytes();
    println!("{name} 用了 {} 個位元組", bytes.len());
}
```

| 文字 | Unicode 字元數 | UTF-8 位元組數 |
| --- | --- | --- |
| `A` | 1 | 1 |
| 劍 | 1 | 3 |
| 劍A | 2 | 4 |

> ⚠️ 直覺陷阱
>
> 「劍」看起來只有一個字，記憶體裡卻要用 3 個位元組存下它。從開頭數過 1 個位元組就切，會切進「劍」的中間。在這個名稱裡，從開頭數過 3 個位元組才是「劍」和 `A` 之間的**字元邊界**，也就是可以切開文字的交界。

---

## 自己試試

完成兩個借看裝備名稱的函式。用 `chars()` 走訪並累計字元數，用 `as_bytes().len()` 數位元組。按 **Ctrl+R** 核對沒有字的名稱、全 ASCII 名稱和中英混合名稱。

```exercise
fn character_count(name: &str) -> usize {
    todo!()
}

fn byte_count(name: &str) -> usize {
    todo!()
}
```

```check
fn main() {
    assert_eq!(character_count(""), 0);
    assert_eq!(byte_count(""), 0);
    assert_eq!(character_count("Sword"), 5);
    assert_eq!(byte_count("Sword"), 5);
    assert_eq!(character_count("劍A"), 2);
    assert_eq!(byte_count("劍A"), 4);
    assert_eq!(character_count("柳木短劍"), 4);
    assert_eq!(byte_count("柳木短劍"), 12);
}
```

```solution
fn character_count(name: &str) -> usize {
    let mut count = 0;
    for _letter in name.chars() {
        count = count + 1;
    }
    count
}

fn byte_count(name: &str) -> usize {
    name.as_bytes().len()
}
```
