## 選擇誰負責保管資料

第 29 課用 `Box` 保管下一個節點，第 30 課用 `Rc` 讓兩個地方共用節點。這類型別讓程式透過一個值存取另一處的資料，也負責管理資料的保管或借用，常叫作**智慧指標**。

| 遊戲需求 | 選擇 | 何時收回資料？ |
| --- | --- | --- |
| 每件裝備由自己的角色保管，裝備放在堆積 | `Box<T>` | 保管它的盒子被收回時 |
| 角色和預覽在同一條執行流程讀取同一份外觀設定 | `Rc<T>` | 最後一個持有它的 `Rc` 被收回時 |

簡單裝備也能直接放在角色欄位。用 `Box::new` 時，盒子保管堆積上的值。把盒子搬給另一個變數，保管責任也一起移交。用 `Rc::clone(&look)` 則多一個共同保管者，增加計數，兩邊指向同一份設定。

> ⚠️ 直覺陷阱
>
> 只有共用讀取時，`Rc<T>` 就夠了。共用設定也有收回的時刻。預覽關掉時角色仍可讀取，等角色也放手，這份設定就能收回。

---

## 要修改時，縮短借用的範圍

若角色和預覽都必須看見更新，可以把 `RefCell<T>` 放進 `Rc`。第 30 課用過 `borrow()` 借看、`borrow_mut()` 借改。`RefCell` 在程式**執行時**檢查那一刻的借用，仍遵守第 10 課的規則：可以同時借給多處讀取，或者只借給一處修改。衝突時，這兩個方法會讓程式中止（panic）。

按 **Ctrl+R**，看預覽如何看到角色修改的同一份設定。把後面的借改動作想像成提早一行，放到借看還在的區塊裡，會在哪一步衝突？

```rust
use std::cell::RefCell;
use std::rc::Rc;

fn main() {
    let weapon = Box::new(String::from("橘之鏢"));
    let player_look = Rc::new(RefCell::new(String::from("甘蔗劍")));
    let preview_look = Rc::clone(&player_look);

    println!("裝備：{}", *weapon);
    {
        let old_look = preview_look.borrow();
        println!("原先：{}", *old_look);
    }
    {
        let mut look = player_look.borrow_mut();
        *look = String::from("橘皮甘蔗劍");
    }
    println!("更新後的預覽：{}", *preview_look.borrow());
}
```

這裡共用的是預覽畫面的名稱設定。小區塊結束時，借來的值被收回，同時結束這一次借用。拿著 `borrow()` 傳回的值沒用到時，借看仍持續到那個值被收回。

```text
預覽借看 ── 區塊結束 → 角色借改 ── 區塊結束 → 預覽再借看
```

---

## 自己試試

完成 `share_look` 和 `change_look`。前者讓預覽共用角色持有的同一份外觀設定，後者短暫借改，更新名稱後結束借用。兩個方法都要保留角色手上的設定。按 **Ctrl+R** 檢查。

```exercise
use std::cell::RefCell;
use std::rc::Rc;

fn share_look(player: &Rc<RefCell<String>>) -> Rc<RefCell<String>> {
    todo!()
}

fn change_look(player: &Rc<RefCell<String>>, name: String) {
    todo!()
}
```

```check
fn main() {
    let player = Rc::new(RefCell::new(String::from("甘蔗劍")));
    let preview = share_look(&player);
    assert!(Rc::ptr_eq(&player, &preview));
    assert_eq!(preview.borrow().as_str(), "甘蔗劍");

    change_look(&player, String::from("橘皮甘蔗劍"));
    assert_eq!(player.borrow().as_str(), "橘皮甘蔗劍");
    assert_eq!(preview.borrow().as_str(), "橘皮甘蔗劍");

    change_look(&preview, String::from("甘蔗劍"));
    assert_eq!(player.borrow().as_str(), "甘蔗劍");
}
```

```solution
use std::cell::RefCell;
use std::rc::Rc;

fn share_look(player: &Rc<RefCell<String>>) -> Rc<RefCell<String>> {
    Rc::clone(player)
}

fn change_look(player: &Rc<RefCell<String>>, name: String) {
    let mut current = player.borrow_mut();
    *current = name;
}
```

在自己的 Cargo 專案建立兩個角色，各給一件由自己保管的武器。讓第一個角色與預覽共用外觀設定，測試更新後預覽看得到，第二個角色的設定和裝備都保留原值。
