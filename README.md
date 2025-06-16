# 🥷⚽ Football Game - NinjaBall ⚽🥷
***Developed by:** Er Jun Yet (33521026)*

***Developed with:** Unreal Engine 5*

***NinjaBall*** is a fast-paced, physics-driven, action-packed football game infused with the stealth, 
agility and elemental mastery of Ninja warriors. Players take control of their selection of Ninja characters 
— each with unique Ninja kick skills and compete in competitive matches with Ninja enemies. ***NinjaBall*** blends 
physics-based gameplay with Ninja special abilities with controlling the ball and precise goal-targeting mechanics.

![NinjaBall_MainMenu.png](NinjaBall_MainMenu.png)
***Designed with:** Canva Professional Account*

## 🎮 Game Overview 🎮

***NinjaBall*** sets in a stylised ninja-themed arena, NinjaBall reimagines football with powerful elemental kicks, 
dynamic player movement and tactical skill usage. Choose your ninja type, master different special kicks
and score stylish goals with goal kick using QTE system (Quick Time Event).

## ⚔️ Core Mechanics ⚔️

### 🥷 Various Ninja Kick Skills 🥷

***NinjaBall***'s core mechanic sets each Ninja having a signature Ninja kick that dramatically changes ordinary football gameplay.

- **🔥 Fire Ninja – Fire Kick 🔥**
    - Performs a powerful kick that shoots out a fire ball that explodes for any enemy contact, blasting them away.


- **⚡ Lightning Ninja – Lightning Kick ⚡**
    - Performs a curved, spinning shot that arcs around defenders for creative defence.


- **🌪️ Wind Ninja – Dash Kick 🌪️**
    - Performs a swift dash while carrying the ball along for breakaways and fast transitions through many enemies.


- **🎯️ Any Ninja – Goal Kick 🎯️**
    - A tactical moment in the game where the player takes a decisive shot on the goal with Quick Time Event (QTE) mechanic. 
    - When the character approaches a predefined goal zone, the game pauses briefly with a slow-mo moment that prompts 
    the player to aim a particular goal target.

### 🌟 Various Ninja Ultimate Powers 🌟
Each Ninja now possesses a game-changing ultimate ability triggered with charge time or conditions:

- **🔥 Fire Ninja – Fire Shower**
  - After 20 seconds of charge, spawns 8 orbiting fireballs forming a defensive perimeter.

- **⚡ Lightning Ninja – Lightning Beam**
  - After 20 seconds of charge, strikes a vertical beam at the ball’s location. Instantly kills any enemy in its radius.

- **❄️ Wind Ninja – Freeze Ice Pack**
  - Spawns Ice Packs when enemies are ragdolled. Picking one up freezes nearby enemies and ground, with no charge cooldown.


## ⚙️ Physics Mechanics ⚙️

***NinjaBall***'s physics mechanics *(demonstrate in core mechanics)* underpin the core gameplay of the **football interactions** that react differently with 
different Ninja’s signature kick with physics concepts like torque, spin, impulse, explosion, dashes and many more.
1. Goal Kick physics
2. Fire Kick physics
3. Lightning Kick physics
4. Dash Kick physics
5. Fire shower physics

## ✨ UI Mechanics ✨

***NinjaBall***'s UI is designed to provide engaging gaming experience during this dynamic, fast-paced gameplay.

- **Ninja Skin Indicator 🥷** - Allows players to select different Ninja avatars.
- **Radial Kick Charge UI ⭕** - Visual indicator for accumulating charges to activate the corresponding Ninja kick skill.
- **Radial Ultimate Charge UI ⭕** - Visual indicator for accumulating charges to activate the corresponding Ninja ultimate power.
- **Booster Kick UI 💥** - Visual indicator for boost feedback for Lightning Kick.
- **Goal Target UI 🎯** - Allows precision goal shot selection via hovering target UI markers on the goal.
- **Mini map 🗺️** - Shows a bird’s eye view of the field to track Ninja enemies and ball position.

![NinjaBall_InGameUI.png](NinjaBall_InGameUI.png)

## 🤖 AI Elements 🤖
***NinjaBall*** is designed with a grand sophisticated football field with mirror walls, trapdoors and gravity wells,
with spacious navigation mesh and jump points covered at most possible areas for AI Ninja enemies.
One core AI behaviour the AI enemies have is **Goal Save behaviour**, where enemies can guard the goal and will jump left or right to block goals potentially when player is near the goal with a ball.

## 🧊 Dynamic Material Effects 🧊

**Frozen Material Effect**
- Wind Ninja applies a freezing transition on enemies using a dynamic material function `MF_Frozen`.
- Visual freeze grows over time using scalar user parameters like `Amount`, `Frozen Intensity`, and `Noise Intensity`.
- Controlled in C++ during gameplay when enemies are frozen by the ice pack.

## ⚡ Niagara Particle System ⚡

**Lightning Beam Effect (NS_LightningBeam)**
- Activated by Lightning Ninja’s ultimate. Spawns a vertical beam at the ball location.
- Beam kills all enemies within radius and lasts as long as the player holds R (max 5 seconds).
- Controlled by one exposed user param: `BeamLifetime`.
- Built using 6 complex emitters for core, fresnel, crackle, glow and ambient sparks.

**Fire Shower Effect (NS_FireBall)**
- Activated by Fire Ninja's ultimate. Summons 8 orbiting fireballs that repel enemies.
- Fireballs flowing down from sky repels enemies to not approach near the player.
- Built using 4 complex emitters for fireball, trail, trail 2 and smoke trail.

## 💾 Game Save System 💾

NinjaBall supports saving player progress in mid-match:

- Player and Enemy Score
- Ball position, rotation and velocity
- Player stamina, ninja type, experience
- Enemy freeze status and ragdoll states
- Frozen floors and active ice zones
- Current ultimate charge and active abilities

Saved data ensures matches resume precisely with preserved effects and positions.

## 🕹️ Game Controls 🕹️
***NinjaBall*** has a comprehensive game controls for player as shown below.

| Action                       | Description                       | Key/Input             |
|------------------------------|-----------------------------------|-----------------------|
| Move Forward                 | Move Ninja forward                | W                     |
| Move Backward                | Move Ninja backward               | S                     |
| Move Left                    | Move Ninja leftward               | A                     |
| Move Right                   | Move Ninja rightward              | D                     |
| Look Around                  | Look using mouse                  | Mouse Cursor Movement |
| Use / Interact               | Interact with environment objects | Right Mouse Button    |
| Jump                         | Jump upwards                      | Backspace             |
| Sprint                       | Run forward                       | Left Shift            |
| Kick                         | Basic forward kick                | Left Mouse Button     |
| Goal Kick                    | Start QTE targeting for goal      | Caps Lock             |
| Switch Fire Ninja            | Switch to Fire Ninja              | 1                     |
| Switch Banana Ninja          | Switch to Banana Ninja            | 2                     |
| Switch Wind Ninja            | Switch to Wind Ninja              | 3                     |
| Fire Kick                    | Perform powerful explosive kick   | Q / E                 |
| Lightning Kick (Left Curve)  | Start left curved lightning kick  | Q (hold & release)    |
| Lightning Kick (Right Curve) | Start right curved lightning kick | E (hold & release)    |
| Dash Kick                    | Dash forward with or without ball | Q / E                 |
| Ultimate power (All ninjas)  | Use current ninja’s ultimate      | R (hold to prolong)   |
| Pause Game                   | Pause and open pause menu         | P                     |
