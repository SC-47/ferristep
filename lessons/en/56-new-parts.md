## What questions does a new event look need to answer

After joining the Hot-Spring Festival, Capybara unlocks the “Orange Lantern Sugarcane Sword” look. This part only has to let the screen ask for a name, so it implements lesson 55's `Appearance`. The weapon still reports its bonus through `AttackBonus`, and a list of charms can keep going to lesson 52's `total_bonus`.

> ⚠️ Intuition trap
>
> The shared agreement should match what callers actually do. If every look had to return an attack bonus, the Orange Lantern Sugarcane Sword would have to fill in a number the screen never uses. Someone reading that number later might even think changing the look changes the bonus.

Every slot in the look list below uses lesson 55's `Box<dyn Appearance>`, so two boxes can hold different parts. The menu keeps using the same loop to call `label()`. Press **Ctrl+R** to confirm both the old and the new look display.

```rust
trait Appearance {
    fn label(&self) -> &str;
}

struct SugarcaneSwordLook;
impl Appearance for SugarcaneSwordLook {
    fn label(&self) -> &str { "Sugarcane Sword" }
}

struct FestivalLook;
impl Appearance for FestivalLook {
    fn label(&self) -> &str { "Orange Lantern Sugarcane Sword" }
}

fn main() {
    let looks: Vec<Box<dyn Appearance>> = vec![
        Box::new(SugarcaneSwordLook),
        Box::new(FestivalLook),
    ];
    for look in &looks {
        println!("{}", look.label());
    }
}
```

---

## Let old saves still find the original weapon

Lesson 48's offline save used four numbers, in the order weapon, cape, skill, and checkpoint. This lesson adds an optional look number at the end. When an old file is read, the four fields are read in their original order and the look counts as not chosen. That way the weapon the player already equipped carries over.

| Text read | Name to show | Weapon bonus |
| --- | --- | --- |
| `1,2,3,4` | Orange Dart | 8 |
| `1,2,3,4,1` | Sugarcane Sword | 8 |
| `1,2,3,4,2` | Orange Lantern Sugarcane Sword | 8 |

The example looks up the weapon number and the look number separately. `Option<Box<dyn Appearance>>` lets the look field hold a box, or hold `None` to mean there's no transmog. When borrowing a name from the look or the weapon, reuse lesson 53's idea: the text the screen shows comes from the part the current gear is holding.

---

## Project — Transmog and free loadouts

In your own Cargo game project, give the Orange Dart, the Hot-Spring Towel Cape, and the Orange Toss skill each their own field. Use one optional field to store the weapon's look choice, and when loading a save, use each number to find the gear and the look. Swap a weapon by hand, pick a skill, then change the look, and check the screen name, the attack bonus, and the chosen skill.

Run the cases below with `cargo test`. Having the tests check both the screen name and the gear bonus is what catches a transmog that wrongly changes the weapon.

- Read an old four-field save, and check the original name, the weapon bonus, the cape, the skill, and the checkpoint.
- Read a new save with a look, switch between the two looks, then go back to the original. Check the weapon bonus each time.
- Add a new event look: have it implement `Appearance` and connect it to a look number, reusing the existing gear calculations. When a save with an unknown look number is read, report that the contents are wrong.

---

## Try it yourself

The starter code already parses save text into four required numbers and one optional look number. Implement `label()` for `FestivalLook` to return “Orange Lantern Sugarcane Sword”, then make look number 2 build it in `restore_look`. The weapon and the other fields are already wired up. Press **Ctrl+R** to check the old save, both looks, and going back to the original.

The save-reading code reuses lesson 48's way of splitting fields. `next_id` is the closure style from lesson 19, and each call takes the next required field. `ok_or` returns an error when a field is missing, and `map_err` makes the report uniform when a number can't be read. `&'static str` is used here to return fixed error text written in the program, text that stays available for as long as the program runs.

```exercise
trait Appearance {
    fn label(&self) -> &str;
}

trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

struct SugarcaneSwordLook;
impl Appearance for SugarcaneSwordLook {
    fn label(&self) -> &str { "Sugarcane Sword" }
}

struct FestivalLook;
impl Appearance for FestivalLook {
    fn label(&self) -> &str {
        todo!()
    }
}

struct Weapon {
    name: String,
    sharpness: i32,
}

impl AttackBonus for Weapon {
    fn attack_bonus(&self) -> i32 { self.sharpness }
}

struct Loadout {
    weapon: Weapon,
    cape: u32,
    skill: u32,
    checkpoint: u32,
    look: Option<Box<dyn Appearance>>,
}

impl Loadout {
    fn display_name(&self) -> &str {
        match &self.look {
            Some(look) => look.label(),
            None => self.weapon.name.as_str(),
        }
    }
}

fn restore_look(id: u32) -> Result<Box<dyn Appearance>, &'static str> {
    match id {
        1 => Ok(Box::new(SugarcaneSwordLook)),
        2 => todo!(),
        _ => Err("Unknown look"),
    }
}

fn restore_weapon(id: u32) -> Result<Weapon, &'static str> {
    let (name, sharpness) = match id {
        1 => ("Orange Dart", 8),
        2 => ("Sprout Shortsword", 3),
        _ => return Err("Unknown weapon"),
    };
    Ok(Weapon { name: String::from(name), sharpness })
}

fn parse_id(field: &str) -> Result<u32, &'static str> {
    field.parse().map_err(|_| "Bad save format")
}

fn read_loadout(text: &str) -> Result<Loadout, &'static str> {
    let mut fields = text.split(',');
    let mut next_id = || parse_id(fields.next().ok_or("Bad save format")?);
    let weapon = restore_weapon(next_id()?)?;
    let cape = next_id()?;
    let skill = next_id()?;
    let checkpoint = next_id()?;
    let look = match fields.next() {
        Some(field) => Some(restore_look(parse_id(field)?)?),
        None => None,
    };
    if fields.next().is_some() {
        return Err("Bad save format");
    }
    Ok(Loadout { weapon, cape, skill, checkpoint, look })
}
```

```check
fn main() {
    let mut old = read_loadout("1,2,3,4").unwrap();
    assert_eq!(old.display_name(), "Orange Dart");
    assert_eq!(old.weapon.attack_bonus(), 8);
    assert_eq!((old.cape, old.skill, old.checkpoint), (2, 3, 4));

    let sugarcane = read_loadout("1,2,3,4,1").unwrap();
    assert_eq!(sugarcane.display_name(), "Sugarcane Sword");
    assert_eq!(sugarcane.weapon.attack_bonus(), 8);

    old.look = Some(restore_look(2).unwrap());
    assert_eq!(old.display_name(), "Orange Lantern Sugarcane Sword");
    assert_eq!(old.weapon.attack_bonus(), 8);

    let mut festival = read_loadout("2,6,7,9,2").unwrap();
    assert_eq!(festival.display_name(), "Orange Lantern Sugarcane Sword");
    assert_eq!(festival.weapon.attack_bonus(), 3);
    assert_eq!((festival.cape, festival.skill, festival.checkpoint), (6, 7, 9));

    festival.look = None;
    assert_eq!(festival.display_name(), "Sprout Shortsword");
    assert_eq!(festival.weapon.attack_bonus(), 3);
    assert!(read_loadout("1,2,3,4,9").is_err());
}
```

```solution
trait Appearance {
    fn label(&self) -> &str;
}

trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

struct SugarcaneSwordLook;
impl Appearance for SugarcaneSwordLook {
    fn label(&self) -> &str { "Sugarcane Sword" }
}

struct FestivalLook;
impl Appearance for FestivalLook {
    fn label(&self) -> &str {
        "Orange Lantern Sugarcane Sword"
    }
}

struct Weapon {
    name: String,
    sharpness: i32,
}

impl AttackBonus for Weapon {
    fn attack_bonus(&self) -> i32 { self.sharpness }
}

struct Loadout {
    weapon: Weapon,
    cape: u32,
    skill: u32,
    checkpoint: u32,
    look: Option<Box<dyn Appearance>>,
}

impl Loadout {
    fn display_name(&self) -> &str {
        match &self.look {
            Some(look) => look.label(),
            None => self.weapon.name.as_str(),
        }
    }
}

fn restore_look(id: u32) -> Result<Box<dyn Appearance>, &'static str> {
    match id {
        1 => Ok(Box::new(SugarcaneSwordLook)),
        2 => Ok(Box::new(FestivalLook)),
        _ => Err("Unknown look"),
    }
}

fn restore_weapon(id: u32) -> Result<Weapon, &'static str> {
    let (name, sharpness) = match id {
        1 => ("Orange Dart", 8),
        2 => ("Sprout Shortsword", 3),
        _ => return Err("Unknown weapon"),
    };
    Ok(Weapon { name: String::from(name), sharpness })
}

fn parse_id(field: &str) -> Result<u32, &'static str> {
    field.parse().map_err(|_| "Bad save format")
}

fn read_loadout(text: &str) -> Result<Loadout, &'static str> {
    let mut fields = text.split(',');
    let mut next_id = || parse_id(fields.next().ok_or("Bad save format")?);
    let weapon = restore_weapon(next_id()?)?;
    let cape = next_id()?;
    let skill = next_id()?;
    let checkpoint = next_id()?;
    let look = match fields.next() {
        Some(field) => Some(restore_look(parse_id(field)?)?),
        None => None,
    };
    if fields.next().is_some() {
        return Err("Bad save format");
    }
    Ok(Loadout { weapon, cape, skill, checkpoint, look })
}
```

---

## What you can take with you

Write down the behavior callers need first, then let each part decide how to do it. Put parts that each have a purpose in different fields, and you can swap out just one of them. When Capybara puts on the Orange Lantern Sugarcane Sword, the screen changes its name, while the results still ask the weapon in hand for its attack bonus. When you extend a website's notification methods or a data analysis's presentation, you can likewise let a new part plug into the existing flow, then test the original behavior.

Rust uses traits to write down a behavior agreement, generics to let different types use the same steps, and `Box<dyn Trait>` to let a field take different implementations. Lifetimes describe borrowing relationships, while `Box` and `Rc` write exclusive and shared keeping into the types. When data needs to be both shared and changed, you can borrow briefly to change it through `RefCell`, and the program checks the borrows at runtime.
