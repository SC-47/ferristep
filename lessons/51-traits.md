## 先約定一件裝備能做的事

第 6 部要做**幻化**。卡比巴拉可以換掉武器在畫面上的樣子，繼續用原本的攻擊加成。第一步是讓遊戲能向裝備問加成。

第 14 課用方法操作結構，第 44 課讓其他模組透過公開方法使用資料。現在武器橘之鏢和護符慢慢芒草結各有不同欄位，但結算畫面只問同一件事：「你加幾點攻擊？」只寫下結算要問的事，把細節留給各種裝備，就是這裡的**抽象**。在 Rust 裡，把這個共同約定寫成 **trait**。

---

## 兩種裝備各自兌現約定

`trait AttackBonus` 列出需要提供的方法。`fn attack_bonus(&self) -> i32;` 以分號結尾，約定借看這件裝備後回傳一個整數。`impl AttackBonus for Weapon` 則為武器填上方法內容。這叫作**實作** trait。

先想會印出哪兩個數字，再按 **Ctrl+R**。看看兩次呼叫的寫法如何對應到不同的欄位。

```rust
trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

struct Weapon {
    sharpness: i32,
}

struct Charm {
    woven_bonus: i32,
}

impl AttackBonus for Weapon {
    fn attack_bonus(&self) -> i32 {
        self.sharpness
    }
}

impl AttackBonus for Charm {
    fn attack_bonus(&self) -> i32 {
        self.woven_bonus
    }
}

fn main() {
    let dart = Weapon { sharpness: 8 };
    let reed = Charm { woven_bonus: 2 };
    println!("橘之鏢 +{}", dart.attack_bonus());
    println!("慢慢芒草結 +{}", reed.attack_bonus());
}
```

> ⚠️ 直覺陷阱
>
> 兩種裝備答的是同一個問題。各自的欄位可以不同，算法也可以不同。只寫一個恰好同名的方法，還沒有向 Rust 宣告這個型別實作了 `AttackBonus`。

---

## 自己試試

為武器和護符填好兩個 `attack_bonus`。武器的加成等於鋒利度加磨刀石提供的點數，護符直接回傳編繩給的點數。練習中的數字都很小。按 **Ctrl+R** 檢查。

```exercise
trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

struct Weapon {
    sharpness: i32,
    sharpening: i32,
}

struct Charm {
    woven_bonus: i32,
}

impl AttackBonus for Weapon {
    fn attack_bonus(&self) -> i32 {
        todo!()
    }
}

impl AttackBonus for Charm {
    fn attack_bonus(&self) -> i32 {
        todo!()
    }
}
```

```check
fn main() {
    let dart = Weapon { sharpness: 8, sharpening: 3 };
    let spare = Weapon { sharpness: 2, sharpening: 0 };
    let reed = Charm { woven_bonus: 4 };
    let knot = Charm { woven_bonus: 0 };

    assert_eq!(AttackBonus::attack_bonus(&dart), 11);
    assert_eq!(AttackBonus::attack_bonus(&spare), 2);
    assert_eq!(AttackBonus::attack_bonus(&reed), 4);
    assert_eq!(AttackBonus::attack_bonus(&knot), 0);
}
```

```solution
trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

struct Weapon {
    sharpness: i32,
    sharpening: i32,
}

struct Charm {
    woven_bonus: i32,
}

impl AttackBonus for Weapon {
    fn attack_bonus(&self) -> i32 {
        self.sharpness + self.sharpening
    }
}

impl AttackBonus for Charm {
    fn attack_bonus(&self) -> i32 {
        self.woven_bonus
    }
}
```

練習通過後，把約定與兩種裝備接到自己的 Cargo 專案。用第 46 課的方式替各種裝備寫測試，再換一組欄位值，確認結算程式只需要呼叫方法。
