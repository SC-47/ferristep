## One field for the weapon's bonus, one for how it looks

**Composition** means joining parts that each handle one job, using fields. The weapon field answers the attack bonus, and the look field answers the name shown on screen. The Orange Dart can look like a Sugarcane Sword on screen while the weapon is still the Orange Dart.

`dyn Appearance` means using a value through the `Appearance` trait: only when the program reaches the call does it look up the method on the actual part. A value used this way is called a **trait object**. `Box<dyn Appearance>` holds the part, so the same field can take the Sugarcane Sword look or any other type that implements `Appearance`. The caller only needs `label()`.

`struct OrangeDart;` declares a struct with no fields, so you can create a value just by writing `OrangeDart`. Look parts can use the same style. See which method each field uses, then press **Ctrl+R**.

```rust
trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

trait Appearance {
    fn label(&self) -> &str;
}

struct OrangeDart;
impl AttackBonus for OrangeDart {
    fn attack_bonus(&self) -> i32 { 8 }
}

struct SugarcaneSwordLook;
impl Appearance for SugarcaneSwordLook {
    fn label(&self) -> &str { "Sugarcane Sword" }
}

struct EquippedWeapon {
    weapon: OrangeDart,
    look: Box<dyn Appearance>,
}

fn main() {
    let gear = EquippedWeapon {
        weapon: OrangeDart,
        look: Box::new(SugarcaneSwordLook),
    };
    let label = gear.look.label();
    let bonus = gear.weapon.attack_bonus();
    println!("Look: {label}, attack +{bonus}");
}
```

---

## Swap in another part, keep the same method

The screen gets the look's name through `label()`. `&self` is the only borrowed input, so Rust automatically ties the returned `&str` to the part being borrowed.

Lesson 52's `Slot<T>` fixes the field's concrete type once it's built: `Slot<SugarcaneSwordLook>` always holds the Sugarcane Sword look. `Box<dyn Appearance>` instead keeps every kind of look in one field type. When you swap in another one, the new box takes over the field, and the next `label()` is answered by the new part.

> ⚠️ Intuition trap
>
> A transmog only updates the look field. If you put the attack points inside the look too, a player changing their style would change their damage. The weapon keeps the weapon's attack rules, and skills stay with the skill slot and skill rules.

---

## Try it yourself

Finish `apply_look` so it puts the look box it receives into the `look` field. The check gives the same weapon the Sugarcane Sword look, then the Orange Peel Sugarcane Sword look, and checks the bonus each time. The caller passes in both looks.

```exercise
trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

trait Appearance {
    fn label(&self) -> &str;
}

struct Weapon {
    sharpness: i32,
}

impl AttackBonus for Weapon {
    fn attack_bonus(&self) -> i32 { self.sharpness }
}

struct EquippedWeapon {
    weapon: Weapon,
    look: Box<dyn Appearance>,
}

impl EquippedWeapon {
    fn apply_look(&mut self, look: Box<dyn Appearance>) {
        todo!()
    }
}
```

```check
struct SugarcaneSwordLook;
impl Appearance for SugarcaneSwordLook {
    fn label(&self) -> &str { "Sugarcane Sword" }
}

struct OrangePeelLook;
impl Appearance for OrangePeelLook {
    fn label(&self) -> &str { "Orange Peel Sugarcane Sword" }
}

fn main() {
    for sharpness in [3, 8] {
        let mut gear = EquippedWeapon {
            weapon: Weapon { sharpness },
            look: Box::new(OrangePeelLook),
        };
        gear.apply_look(Box::new(SugarcaneSwordLook));
        assert_eq!(gear.look.label(), "Sugarcane Sword");
        assert_eq!(gear.weapon.attack_bonus(), sharpness);

        gear.apply_look(Box::new(OrangePeelLook));
        assert_eq!(gear.look.label(), "Orange Peel Sugarcane Sword");
        assert_eq!(gear.weapon.attack_bonus(), sharpness);
    }
}
```

```solution
trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

trait Appearance {
    fn label(&self) -> &str;
}

struct Weapon {
    sharpness: i32,
}

impl AttackBonus for Weapon {
    fn attack_bonus(&self) -> i32 { self.sharpness }
}

struct EquippedWeapon {
    weapon: Weapon,
    look: Box<dyn Appearance>,
}

impl EquippedWeapon {
    fn apply_look(&mut self, look: Box<dyn Appearance>) {
        self.look = look;
    }
}
```

In your own Cargo project, test changing gear and transmog separately. Changing gear swaps the weapon for one with a different bonus; transmog only calls `apply_look`. Compare which fields each test expects to change.
