## Gear choices, equipment slots, and player state

In your side-scroller, Capybara can hold the Orange Dart, wear the Hot-Spring Towel Cape, or use just one of them. A **loadout** is the gear and skills selected for the character. Last lesson's list of candidates can decide which names appear in the menu. Once the player chooses, the character's data keeps track of the gear that's actually equipped.

| Data | How to store it | What it tells you |
| --- | --- | --- |
| Menu | `Vec` | Which items are available to choose? |
| Hand and cloak slots | One `Option<Gear>` each | Is the slot filled, and with what? |
| Learned skills | `HashSet<String>` | Which skills did the player choose? |
| Current player state | `State` | Is Capybara standing, jumping, dead, or reviving? |

Start with a short version that only stores names. The choices list starts with the cape and the ring. Once Capybara equips the cape, the menu can remove its name and you can still borrow the name from the equipped slot.

```rust
fn main() {
    let mut choices = vec!["Hot-Spring Towel Cape", "Soakgrass Ring"];
    let cloak = Some(String::from(choices[0]));
    choices.remove(0);

    println!("Still in the menu: {}", choices[0]);
    match &cloak {
        Some(name) => println!("Wearing {name}"),
        None => println!("The cloak slot is empty"),
    }
}
```

`match &cloak` matches a borrowed value. In `Some(name)`, `name` only borrows the text inside, leaving the cloak slot available to use again.

> ⚠️ Intuition trap
>
> Removing the cape from the list can feel like taking it off. The menu only tracks the choices. To take the cape off, update the character's cloak slot.

---

## Let the state decide when gear counts

After Capybara falls off the wooden bridge, the game keeps the chosen loadout. Gear adds defense while standing or jumping. The bonus pauses while Capybara is dead or reviving.

Lesson 15 used `match` to handle each state. You can do the same for an equipment slot: with `Some`, borrow the gear and read its defense. With `None`, return 0. When two states do the same thing, put `|` between the patterns. The underscore in `State::Reviving(_)` means the countdown number is unused here.

```rust
enum State {
    Standing,
    Jumping,
    Dead,
    Reviving(i32),
}

fn bonus(state: &State, cloak: &Option<i32>) -> i32 {
    match state {
        State::Standing | State::Jumping => match cloak {
            Some(defense) => *defense,
            None => 0,
        },
        State::Dead | State::Reviving(_) => 0,
    }
}

fn main() {
    let cloak = Some(4);
    println!("Before the fall: {}", bonus(&State::Jumping, &cloak));
    println!("While reviving: {}", bonus(&State::Reviving(1), &cloak));
    println!("Back on your feet: {}", bonus(&State::Standing, &cloak));
}
```

This short version puts just a defense number in the cloak slot. The next page's player fields hold the whole item.

---

## Project — Build a player loadout

Finish the program so Capybara can swap gear, pick skills, and use the same loadout after reviving. For now, let the player choose skills directly. You'll add skill prerequisites later.

- In `equip`, take ownership of the gear from the backpack. For the slot names `"hand"` and `"cloak"`, call `replace(gear)` on the matching slot and wrap what it returns in `Ok`. `replace` is an `Option` method. It puts the new gear in and returns the previous contents, either `Some(old_gear)` or `None`. The player can put any old gear back in the backpack. For an invalid slot, give the new gear back with `Err(gear)`.
- In `learn`, store the chosen skill name in `skills`. As in lesson 18, the set keeps one copy if the same skill is picked again.
- In `defense`, use the previous page's rules to calculate the bonus. While standing or jumping, call `slot_defense` on each slot and add the results. While dead or reviving, return 0.

`fall`, `start_revive`, and `tick` are already written so the check can call them in order. They update `state` while the gear and skills stay in their own fields. Press **Ctrl+R** to check an empty slot, a swap in the same slot, an invalid slot, and the loadout before and after reviving.

```exercise
use std::collections::HashSet;

struct Gear {
    name: String,
    defense: i32,
}

enum State {
    Standing,
    Jumping,
    Dead,
    Reviving(i32),
}

struct Player {
    state: State,
    hand: Option<Gear>,
    cloak: Option<Gear>,
    skills: HashSet<String>,
}

fn slot_defense(slot: &Option<Gear>) -> i32 {
    match slot {
        Some(gear) => gear.defense,
        None => 0,
    }
}

impl Player {
    fn equip(&mut self, slot: &str, gear: Gear) -> Result<Option<Gear>, Gear> {
        todo!()
    }

    fn learn(&mut self, skill: &str) {
        todo!()
    }

    fn defense(&self) -> i32 {
        todo!()
    }

    fn fall(&mut self) {
        self.state = State::Dead;
    }

    fn start_revive(&mut self) {
        self.state = State::Reviving(2);
    }

    fn tick(&mut self) {
        self.state = match self.state {
            State::Reviving(seconds) => {
                if seconds > 1 {
                    State::Reviving(seconds - 1)
                } else {
                    State::Standing
                }
            }
            State::Standing => State::Standing,
            State::Jumping => State::Jumping,
            State::Dead => State::Dead,
        };
    }
}
```

```check
fn gear(name: &str, defense: i32) -> Gear {
    Gear { name: String::from(name), defense: defense }
}

fn main() {
    let mut hero = Player {
        state: State::Standing, hand: None, cloak: None, skills: HashSet::new(),
    };
    assert_eq!(hero.defense(), 0);

    let first = hero.equip("hand", gear("Orange Dart", 1));
    assert_eq!(match first { Ok(None) => true, _ => false }, true);
    assert_eq!(hero.defense(), 1);

    let _first_cloak = hero.equip("cloak", gear("Hot-Spring Towel Cape", 4));
    assert_eq!(hero.defense(), 5);
    let swapped = hero.equip("cloak", gear("Lazy Lily Cape", 2));
    let old_name = match swapped {
        Ok(Some(old)) => old.name,
        _ => String::from(""),
    };
    assert_eq!(old_name, "Hot-Spring Towel Cape");
    assert_eq!(hero.defense(), 3);

    let rejected = hero.equip("tail", gear("Soakgrass Ring", 7));
    let returned_name = match rejected {
        Err(returned) => returned.name,
        _ => String::from(""),
    };
    assert_eq!(returned_name, "Soakgrass Ring");
    assert_eq!(hero.defense(), 3);

    hero.learn("Hot-Spring Hop");
    hero.learn("Hot-Spring Hop");
    hero.learn("Slow Step");
    hero.state = State::Jumping;
    assert_eq!(hero.defense(), 3);
    hero.fall();
    assert_eq!(hero.defense(), 0);
    hero.start_revive();
    hero.tick();
    assert_eq!(hero.defense(), 0);
    hero.tick();
    assert_eq!(hero.defense(), 3);
    assert_eq!(hero.skills.len(), 2);
    assert_eq!(hero.skills.contains("Hot-Spring Hop"), true);
    assert_eq!(hero.skills.contains("Slow Step"), true);
    println!("Capybara is back up! Defense: {}, skills learned: {}", hero.defense(), hero.skills.len());
}
```

```solution
use std::collections::HashSet;

struct Gear {
    name: String,
    defense: i32,
}

enum State {
    Standing,
    Jumping,
    Dead,
    Reviving(i32),
}

struct Player {
    state: State,
    hand: Option<Gear>,
    cloak: Option<Gear>,
    skills: HashSet<String>,
}

fn slot_defense(slot: &Option<Gear>) -> i32 {
    match slot {
        Some(gear) => gear.defense,
        None => 0,
    }
}

impl Player {
    fn equip(&mut self, slot: &str, gear: Gear) -> Result<Option<Gear>, Gear> {
        match slot {
            "hand" => Ok(self.hand.replace(gear)),
            "cloak" => Ok(self.cloak.replace(gear)),
            _ => Err(gear),
        }
    }

    fn learn(&mut self, skill: &str) {
        self.skills.insert(String::from(skill));
    }

    fn defense(&self) -> i32 {
        match self.state {
            State::Standing | State::Jumping => {
                slot_defense(&self.hand) + slot_defense(&self.cloak)
            }
            State::Dead | State::Reviving(_) => 0,
        }
    }

    fn fall(&mut self) {
        self.state = State::Dead;
    }

    fn start_revive(&mut self) {
        self.state = State::Reviving(2);
    }

    fn tick(&mut self) {
        self.state = match self.state {
            State::Reviving(seconds) => {
                if seconds > 1 {
                    State::Reviving(seconds - 1)
                } else {
                    State::Standing
                }
            }
            State::Standing => State::Standing,
            State::Jumping => State::Jumping,
            State::Dead => State::Dead,
        };
    }
}
```

---

## What you can take with you

You've used one player value to keep track of Capybara's equipment, skills, and current state. You can even calculate defense at the moment Capybara revives.

- Give each value a named field when several values belong together. When you can only pick one at a time, as with the four player states, list the possible choices.
- Games often distinguish “left blank”, “entered zero”, and “entered something invalid”. Think about which outcome the caller needs to know before choosing how to store it.
- Use a list to look things up by position, a map to look them up by name, and a set to check whether something is present. Break filtering, transforming, and adding up into steps you can check one at a time.

You can take these ideas to other languages. Rust uses `struct` and `enum` to describe the shape of the data, and `Option` and `Result` to express presence and success in the types. The compiler checks that `match` covers every possibility. When going through a list, use what you learned in lessons 09 and 10 to spot whether the code borrows an item or hands it off to a new owner.

Talk through “change cloaks → die → revive” one step at a time. Which field changes each time? When do you only borrow a value? Which skills can Capybara still use afterward?
