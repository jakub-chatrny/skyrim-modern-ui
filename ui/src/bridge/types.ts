// Hand-written mirror of shared/schema/bridge.schema.json. Keep both in sync.

export interface Gauge {
  current: number
  max: number
}

export type SlotId =
  | 'head'
  | 'body'
  | 'hands'
  | 'feet'
  | 'leftHand'
  | 'rightHand'
  | 'mask'
  | 'cloak'
  | 'neck'
  | 'ring'
  | 'ranged'
  | 'ammo'

export type ItemType =
  | 'armor'
  | 'clothing'
  | 'jewelry'
  | 'weapon'
  | 'shield'
  | 'spell'
  | 'ammo'
  | 'torch'

export interface SlotItem {
  formId: string
  name: string
  type: ItemType
  icon: string
  /** URL of the item's picture, made in game and cached; absent or null while there is none. */
  thumb?: string | null
  stats: { label: string; value: string }[]
  /** What the enchantment does; absent or null when there is none. */
  enchantment?: string | null
}

/** An item in the inventory that could go into a slot. */
export interface InventoryItem extends SlotItem {
  count: number
  equipped: boolean
  /** Marked as a favourite in the game; older plugins do not send it. */
  favorite?: boolean
}

/** The plugin's answer to a `listItems` command. */
export interface ItemList {
  slot: SlotId
  items: InventoryItem[]
}

/** Four equipment sets; the active one is whatever is worn now. */
export interface Outfits {
  active: number
  /** False for an outfit that was never used; switching to it keeps the current gear. */
  defined: boolean[]
  /** Items the last switch wanted but the player no longer had. */
  missing: number
  /** The player's names for the outfits, per character; empty for "Outfit N". Older plugins do not send it. */
  names?: string[]
}

export interface Skill {
  id: string
  name: string
  level: number
  progress?: number
}

export interface ActiveEffect {
  name: string
  description: string
  /** Seconds left; -1 when the effect does not run out. */
  remaining: number
  positive: boolean
  kind: 'cold' | 'food' | 'other'
  /** What the effect is, for its icon. Older plugins do not send these. */
  source?: string
  racial?: boolean
  av?: string
  archetype?: string
  school?: string
}

export interface Snapshot {
  schemaVersion: 1
  player: {
    name: string
    level: number
    xpProgress: number
    gold: number
    dragonSouls: number
    carryWeight: Gauge
  }
  vitals: { health: Gauge; stamina: Gauge; magicka: Gauge }
  /** Only present with Survival Mode or a needs mod. */
  survival?: { energy?: Gauge; hunger?: Gauge; thirst?: Gauge; warmth?: Gauge }
  resistances: {
    armor: number
    magic: number
    fire: number
    frost: number
    shock: number
    poison: number
    disease: number
  }
  damage: {
    rightHand: number
    leftHand: number
    ranged: number
    meleeSpeed: number
    rangedSpeed: number
    magicPower: number
  }
  skills: Skill[]
  equipment: Record<SlotId, SlotItem | null>
  outfits: Outfits
  /** Item pictures still being made; the character is off screen while this is above 0. */
  picturesPending: number
  /** Older plugins do not send it. */
  effects?: ActiveEffect[]
  /** Items queued to drop when the screen closes, one form id per copy. */
  dropping?: string[]
  /** The key that opens and closes the screen ("toggleKey" in the settings); older plugins: F4. */
  toggleKey?: string
  /** Older plugins do not send it. */
  levelUp?: LevelUpInfo
}

/** A level-up the player can take (plugin/src/LevelUp.cpp). */
export interface LevelUpInfo {
  /** The XP covers the next level. */
  pending: boolean
  /** False on SE 1.5.97: level up in the game's skills menu instead. */
  supported: boolean
  nextLevel: number
  /** Added to the chosen attribute (iAVDhmsLevelUp, 10). */
  gain: number
  /** Added to carry weight when Stamina is chosen (fLevelUpCarryWeightMod, 5). */
  carryGain: number
  health: number
  magicka: number
  stamina: number
}

export type Attribute = 'health' | 'magicka' | 'stamina'

/** Distance and compass direction from the player, when in the same world. */
export interface Bearing {
  metres?: number
  direction?: string
}

/** The Map tab's panels (plugin/src/Map.cpp). The map itself is the game's own. */
export interface MapInfo {
  /** opening: asked the game for its map; unavailable: the game would not open it here. */
  state: 'opening' | 'open' | 'unavailable'
  place?: string
  hold?: string
  date?: string
  time?: string
  /** The custom marker the player placed. */
  marker?: Bearing & { near?: string }
  counts?: { discovered: number; cleared: number; fastTravel: number }
  /** The game's map keys, as names ("T", "Right click"); missing when unbound. */
  keys?: { placeMarker?: string; playerPosition?: string; localMap?: string; click?: string }
}

/** The marker the game's map has selected (under the cursor). */
export interface MapSelection extends Bearing {
  id: string
  name: string
  type?: string
  hold?: string
  place?: string
  discovered?: boolean
  cleared?: boolean
  fastTravel?: boolean
}

/** Inventory tab categories, in the order of the design's submenu. */
export type InventoryCategory = 'weapons' | 'armor' | 'potions' | 'food' | 'ingredients' | 'books' | 'misc'

/** Skyrim has none; the plugin derives it from the enchantment (see Snapshot.cpp). */
export type Rarity = 'common' | 'rare' | 'epic' | 'legendary'

/** One kind of item the player carries, for the Inventory tab. */
export interface InventoryEntry {
  formId: string
  name: string
  category: InventoryCategory
  /** "Heavy Armor · Body", "One-handed · Sword", "Potion", ... */
  typeLabel: string
  count: number
  worn: boolean
  favorite: boolean
  /** Damage for weapons and ammo, armor for armor with a rating; weight and value always. */
  stats: { damage?: number; armor?: number; weight: number; value: number }
  enchantments: { name: string; element: 'frost' | 'fire' | 'shock' | 'holy' }[]
  rarity: Rarity
  /** What the item does or is: enchantment, potion effects, book card text. */
  description: string | null
  /** What the game knows beyond the card text: skill, speed, what a book teaches, a soul gem's soul, ... */
  facts?: { label: string; value: string }[]
  thumb: string | null
}

/** The plugin's answer to `listInventory`. */
export interface Inventory {
  items: InventoryEntry[]
}

/** Quest kinds, from the quest record's type. */
export type QuestType =
  | 'main'
  | 'companions'
  | 'college'
  | 'thieves'
  | 'darkBrotherhood'
  | 'civilWar'
  | 'dawnguard'
  | 'dragonborn'
  | 'daedric'
  | 'side'
  | 'misc'

export interface QuestTarget {
  /** The target's name ("Lucan Valerius"). */
  name: string
  /** Where it is ("Riverwood Trader") and the places around that ("Riverwood  ·  Whiterun Hold"). */
  place?: string
  region?: string
  /** From the player, when both are in the same world or cell. */
  metres?: number
  direction?: string
}

export interface QuestObjective {
  text: string
  state: 'active' | 'completed' | 'failed'
  target?: QuestTarget
}

export interface Quest {
  id: string
  name: string
  type: QuestType
  /** Shown on the compass (TESQuest::IsActive). */
  tracked: boolean
  completed: boolean
  /** Active first, newest first. */
  objectives: QuestObjective[]
  /** Journal entries, newest first. */
  journal: string[]
}

/** The plugin's answer to `listQuests`. */
export interface QuestLog {
  quests: Quest[]
}

export type School = 'alteration' | 'conjuration' | 'destruction' | 'illusion' | 'restoration'

export interface Spell {
  id: string
  name: string
  school: School
  /** 0 Novice .. 4 Master, from the main effect's minimum skill. */
  tier: number
  /** The row within the school: fire, frost, shock, healing, wards, ... (see lib/magic.ts). */
  line: string
  /** Place within its tier: aimed spells first, runes and walls last. */
  order: number
  known: boolean
  /** Magicka cost for this character. */
  cost: number
  minimumSkill: number
  /** Price of the tome that teaches it; null when none does. */
  tome: number | null
  /** "Fire and Forget", "Concentration". */
  cast: string
  hand: 'left' | 'right' | 'both' | null
  twoHanded: boolean
  favorite: boolean
  description: string
}

export interface Power {
  id: string
  name: string
  lesser: boolean
  equipped: boolean
  favorite: boolean
  description: string
}

export interface Shout {
  id: string
  name: string
  equipped: boolean
  favorite: boolean
  words: { word: string; translation: string; known: boolean; unlocked: boolean; cooldown: number }[]
  description: string
}

/** The plugin's answer to `listMagic`. */
export interface Spellbook {
  skills: Record<School, number>
  spells: Spell[]
  powers: Power[]
  shouts: Shout[]
}

export interface Perk {
  /** Form id of its first rank. */
  id: string
  name: string
  /** Grid position from the game's perk tree; y grows upwards. */
  x: number
  y: number
  ranks: number
  /** Ranks taken. */
  rank: number
  /** Skill level the next rank needs (or the last rank, once all are taken). */
  requires: number
  /** Can be taken now: a perk point left, the perk before it taken, its conditions met. */
  available: boolean
  root: boolean
  description: string
  /** Perks that follow it. */
  links: string[]
}

export interface SkillTree {
  id: string
  name: string
  tree: 'warrior' | 'mage' | 'thief'
  level: number
  /** Towards the next level, 0..1. */
  progress?: number
  ranksTaken: number
  ranksTotal: number
  perks: Perk[]
}

/** The plugin's answer to `listSkills`. */
export interface SkillTrees {
  perkPoints: number
  skills: SkillTree[]
}

export type Command =
  | { type: 'ready' }
  | { type: 'close' }
  | { type: 'equip'; formId: string; slot?: SlotId }
  | { type: 'unequip'; slot: SlotId }
  | { type: 'listItems'; slot: SlotId }
  | { type: 'switchOutfit'; index: number }
  | { type: 'drop'; formId: string }
  | { type: 'favorite'; formId: string }
  | { type: 'listInventory' }
  /** Enter on the Inventory tab: worn gear comes off, other gear goes on, potions and food are consumed. */
  | { type: 'use'; formId: string }
  /**
   * The Inventory tab: open hides the character; formId is shown in 3D in
   * rect (fractions of the window), which the page leaves transparent.
   */
  | {
      type: 'preview'
      open: boolean
      formId?: string | null
      rect?: { left: number; top: number; width: number; height: number }
    }
  /** Turn the 3D preview about its vertical axis. */
  | { type: 'turn'; degrees: number }
  /** Turn the character in place on the Character tab; the camera stays. */
  | { type: 'turnCharacter'; degrees: number }
  | { type: 'listQuests' }
  /** Track or untrack a quest on the compass. */
  | { type: 'trackQuest'; questId: string }
  /** Close the screen and open the game's map. */
  | { type: 'showMap' }
  /** The tab the page shows; on Map the plugin opens the game's map under the page. */
  | { type: 'tab'; tab: string }
  | { type: 'listMap' }
  /** A text field opened or closed: while on, the plugin sends typed characters (window.smuiText). */
  | { type: 'textEntry'; on: boolean }
  /** Name an outfit (up to 16 characters; empty gives back "Outfit N"). */
  | { type: 'renameOutfit'; index: number; name: string }
  /** Take the waiting level-up, raising this attribute. */
  | { type: 'levelUp'; attribute: Attribute }
  | { type: 'listMagic' }
  /** A spell into a hand; a power or shout into the voice slot. */
  | { type: 'equipMagic'; formId: string; where: 'left' | 'right' | 'voice' }
  | { type: 'favoriteMagic'; formId: string }
  | { type: 'listSkills' }
  /** Take the next rank of a perk (formId: its first rank). */
  | { type: 'unlockPerk'; formId: string }

export interface Bridge {
  /** True when no game is attached and data comes from the fixture. */
  readonly mock: boolean
  send(command: Command): void
}
