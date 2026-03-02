# DiedCorrectly

A terminal RPG written in C++20 using [FTXUI](https://github.com/ArthurSonzogni/FTXUI) for rendering. Fight enemies, manage inventory, craft weapons, level up skills, and survive as long as you can.

## Screenshots

![Bonfire](screenshots/bonfire.png)
![Fight](screenshots/fight.png)

## Requirements

- CMake 3.16+
- C++20 compiler (GCC 10+ or Clang 12+)
- Git (for submodules)

## Build

```bash
git clone --recurse-submodules https://github.com/yourusername/DiedCorrectly.git
cd DiedCorrectly
cmake -B build
cmake --build build
./build/DiedCorrectly
```

## Controls

### Hub

| Key | Action |
|-----|--------|
| `1` | Fight |
| `2` | Visit Wizard |
| `3` | Sleep (restore needs) |
| `4` | Eat |
| `5` | Drink |
| `6` | Skills |
| `7` | Shop |
| `8` | Inventory |
| `9` | Workbench |
| `0` | Search area |
| `F` | Light fire |
| `W` | Warm up at fire |

### Battle

| Key | Action |
|-----|--------|
| `1` / `A` | Attack |
| `2` | Shoot (shotgun) |
| `3` | Reload shotgun |
| `4` | Use heal potion |
| `5` | Use mana potion |
| `6` | Shield block |
| `7` | Cast Sharp Weapon |
| `8` | Cast Invisibility |
| `9` | Parry |
| `B` | Flee |

## License

MIT
