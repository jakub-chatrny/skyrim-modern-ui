// A tiny stand-in for the game, used when the page runs in a normal browser.
// It answers the same commands the plugin does, from the fixture plus a few
// invented inventory items, so the whole screen can be developed without Skyrim.
import type { BridgeHandlers } from './index'
import { mockSkillTrees, mockSpellbook } from './mockMagic'
import type { Command, InventoryEntry, InventoryItem, MapInfo, MapSelection, Quest, SlotId, SlotItem, Snapshot } from './types'

// structuredClone is not guaranteed in Ultralight's WebKit; keep one way of copying.
const clone = <T>(value: T): T => JSON.parse(JSON.stringify(value)) as T

const item = (
  formId: string,
  name: string,
  type: SlotItem['type'],
  icon: string,
  stats: [string, string][],
  enchantment?: string,
): SlotItem => ({
  formId,
  name,
  type,
  icon,
  stats: stats.map(([label, value]) => ({ label, value })),
  enchantment: enchantment ?? null,
})

// Extra things "in the inventory", per slot, besides what the fixture has equipped.
const SPARE: Partial<Record<SlotId, [SlotItem, number][]>> = {
  head: [
    [item('0x00012E4D', 'Iron Helmet', 'armor', 'armor-head', [['Armor', '15'], ['Weight', '5.0']]), 1],
    [item('0x00013913', 'Leather Helmet', 'armor', 'armor-head', [['Armor', '12'], ['Weight', '2.0']]), 2],
    [item('0x00010594', 'Novice Hood', 'clothing', 'clothing-head', [['Weight', '1.0']]), 1],
  ],
  body: [[item('0x00012E49', 'Iron Armor', 'armor', 'armor-body', [['Armor', '25'], ['Weight', '30.0']]), 1]],
  hands: [[item('0x00012E46', 'Iron Gauntlets', 'armor', 'armor-hands', [['Armor', '10'], ['Weight', '5.0']]), 1]],
  feet: [[item('0x00012E4B', 'Iron Boots', 'armor', 'armor-feet', [['Armor', '10'], ['Weight', '6.0']]), 1]],
  leftHand: [
    [item('0x00012EB6', 'Iron Shield', 'shield', 'shield', [['Armor', '20'], ['Weight', '12.0']]), 1],
    [item('0x0001397E', 'Iron Dagger', 'weapon', 'weapon-dagger', [['Damage', '4'], ['Speed', '1.30'], ['Weight', '2.0']]), 3],
    [item('0x0001D4EC', 'Torch', 'torch', 'torch', [['Weight', '0.5']]), 5],
  ],
  rightHand: [
    [item('0x00013790', 'Iron War Axe', 'weapon', 'weapon-axe', [['Damage', '9'], ['Speed', '0.90'], ['Weight', '11.0']]), 1],
    [item('0x0001359D', 'Iron Greatsword', 'weapon', 'weapon-greatsword', [['Damage', '15'], ['Speed', '0.70'], ['Weight', '16.0']]), 1],
    [item('0x0001397E', 'Iron Dagger', 'weapon', 'weapon-dagger', [['Damage', '4'], ['Speed', '1.30'], ['Weight', '2.0']]), 3],
  ],
  neck: [
    [
      item('0x000C8915', 'Amulet of Akatosh', 'jewelry', 'jewelry-neck', [['Weight', '1.0']],
        'Magicka regenerates 25% faster.'),
      1,
    ],
  ],
  ring: [
    [item('0x0001CF2B', 'Gold Ring', 'jewelry', 'jewelry-ring', [['Weight', '0.3']]), 2],
    [
      item('0x000877F1', 'Gold Ring of Major Wielding', 'jewelry', 'jewelry-ring', [['Weight', '0.3']],
        'One-handed weapons do 25% more damage.'),
      1,
    ],
    [item('0x0003B97C', 'Silver Ring', 'jewelry', 'jewelry-ring', [['Weight', '0.3']]), 1],
  ],
  ranged: [[item('0x0003B562', 'Long Bow', 'weapon', 'weapon-bow', [['Damage', '6'], ['Speed', '1.00'], ['Weight', '5.0']]), 1]],
  ammo: [[item('0x0001397D', 'Iron Arrow', 'ammo', 'ammo-arrow', [['Damage', '8'], ['Count', '120']]), 120]],
}

// Inventory tab extras: things that never go into a slot.
type Extra = Omit<InventoryEntry, 'worn' | 'favorite' | 'thumb' | 'enchantments' | 'rarity'> &
  Partial<Pick<InventoryEntry, 'enchantments' | 'rarity'>>
const EXTRAS: Extra[] = [
  // Showcases for the epic and legendary frames.
  { formId: '0x0001C4E6', name: 'Dawnbreaker', category: 'weapons', typeLabel: 'One-handed · Sword', count: 1,
    stats: { damage: 12, weight: 10, value: 740 }, rarity: 'legendary',
    facts: [{ label: 'Skill', value: 'One-Handed' }, { label: 'Speed', value: '1.00' }, { label: 'Reach', value: '1.00' },
      { label: 'Stagger', value: '0.75' }, { label: 'Critical damage', value: '6' }],
    enchantments: [{ name: 'Fire Damage', element: 'fire' }],
    description: 'Burns the target for 10 points. Undead targets may explode, burning and turning nearby undead.' },
  { formId: '0x0007C110', name: 'Ring of the Storm and Frost', category: 'armor', typeLabel: 'Jewelry · Ring', count: 1,
    stats: { weight: 0.3, value: 1203 }, rarity: 'epic',
    enchantments: [{ name: 'Resist Frost', element: 'frost' }, { name: 'Resist Shock', element: 'shock' }],
    description: 'Increases Frost Resistance by 30%. Increases Shock Resistance by 30%.' },
  { formId: '0x0003EADE', name: 'Potion of Minor Healing', category: 'potions', typeLabel: 'Potion', count: 4,
    stats: { weight: 0.5, value: 17 }, description: 'Restore 25 points of Health.' },
  { formId: '0x0003EAE3', name: 'Potion of Minor Magicka', category: 'potions', typeLabel: 'Potion', count: 2,
    stats: { weight: 0.5, value: 20 }, description: 'Restore 25 points of Magicka.' },
  { formId: '0x00065C99', name: 'Sweetroll', category: 'food', typeLabel: 'Food', count: 3,
    stats: { weight: 0.5, value: 2 }, description: 'Restores 2 points of Health.' },
  { formId: '0x000F4314', name: 'Vegetable Soup', category: 'food', typeLabel: 'Food', count: 1,
    stats: { weight: 0.5, value: 5 }, description: 'Restores 1 points of Health and Stamina per second for 720 seconds.' },
  { formId: '0x00077E1C', name: 'Blue Mountain Flower', category: 'ingredients', typeLabel: 'Ingredient', count: 6,
    stats: { weight: 0.1, value: 2 }, description: 'Restore Health. Fortify Conjuration.' },
  { formId: '0x00059B86', name: 'Nirnroot', category: 'ingredients', typeLabel: 'Ingredient', count: 1,
    stats: { weight: 0.2, value: 10 }, description: 'Effects not yet discovered.' },
  { formId: '0x000A26F1', name: 'Spell Tome: Oakflesh', category: 'books', typeLabel: 'Spell Tome', count: 1,
    stats: { weight: 1, value: 45 }, description: null,
    facts: [{ label: 'Teaches', value: 'Oakflesh' }, { label: 'Learned', value: 'No' }] },
  { formId: '0x0001B3D3', name: 'The Lusty Argonian Maid, v1', category: 'books', typeLabel: 'Book', count: 1,
    stats: { weight: 1, value: 15 }, description: null },
  { formId: '0x0005ACE4', name: 'Iron Ingot', category: 'misc', typeLabel: 'Miscellaneous', count: 5,
    stats: { weight: 1, value: 7 }, description: null },
  { formId: '0x0000000A', name: 'Lockpick', category: 'misc', typeLabel: 'Miscellaneous', count: 12,
    stats: { weight: 0, value: 3 }, description: null },
  { formId: '0x0002E4FF', name: 'Petty Soul Gem', category: 'misc', typeLabel: 'Soul Gem', count: 2,
    stats: { weight: 0.1, value: 10 }, description: null,
    facts: [{ label: 'Capacity', value: 'Petty' }, { label: 'Soul', value: 'Empty' }] },
]

// Slot items as the Inventory tab sees them.
const CATEGORY: Record<SlotItem['type'], InventoryEntry['category']> = {
  armor: 'armor', clothing: 'armor', jewelry: 'armor', shield: 'armor',
  weapon: 'weapons', ammo: 'weapons', spell: 'misc', torch: 'misc',
}
const LABEL: Partial<Record<SlotId, string>> = {
  head: 'Head', body: 'Body', hands: 'Hands', feet: 'Feet', neck: 'Jewelry · Neck', ring: 'Jewelry · Ring',
  leftHand: 'Shield', rightHand: 'One-handed', ranged: 'Bow', ammo: 'Arrow',
}
const statNumber = (entry: SlotItem, label: string) => {
  const stat = entry.stats.find((s) => s.label === label)
  return stat ? Number(stat.value) : undefined
}

// The quests of the Quests / Iter 1 design.
const one = (text: string): Quest['objectives'] => [{ text, state: 'active' }]
const QUESTS: Quest[] = [
  { id: '0x0002610C', name: 'Bleak Falls Barrow', type: 'main', tracked: true, completed: false,
    objectives: one('Retrieve the Dragonstone'), journal: ['Farengar wants me to fetch a Dragonstone from Bleak Falls Barrow.'] },
  { id: '0x0001EA5F', name: 'Take Up Arms', type: 'companions', tracked: false, completed: false,
    objectives: one('Talk to Kodlak Whitemane'), journal: ['I have joined the Companions.'] },
  { id: '0x0001F258', name: 'First Lessons', type: 'college', tracked: false, completed: false,
    objectives: one('Attend Tolfdir\'s lesson'), journal: ['I have been admitted to the College of Winterhold.'] },
  { id: '0x000D7D69', name: 'A Chance Arrangement', type: 'thieves', tracked: false, completed: false,
    objectives: [{ text: 'Plant Brand-Shei\'s ring', state: 'active' }, { text: 'Steal Madesi\'s ring', state: 'active' }],
    journal: ['Brynjolf wants me to steal a ring and plant it on Brand-Shei.'] },
  { id: '0x00023F3F', name: 'The Black Star', type: 'daedric', tracked: false, completed: false,
    objectives: one('Talk to Nelacar'), journal: ['Azura asked me to find the elf Nelacar.'] },
  { id: '0x0004D8D6', name: 'A Daedra\'s Best Friend', type: 'daedric', tracked: false, completed: false,
    objectives: one('Talk to Barbas'), journal: ['A dog named Barbas asked me to follow him.'] },
  { id: '0x0001BFC3', name: 'The Golden Claw', type: 'side', tracked: true, completed: false,
    objectives: [
      { text: 'Return the Golden Claw to Lucan Valerius', state: 'active',
        target: { name: 'Lucan Valerius', place: 'Riverwood Trader', region: 'Riverwood  ·  Whiterun Hold', metres: 2400, direction: 'South-east' } },
      { text: 'Retrieve the Golden Claw', state: 'completed' },
    ],
    journal: [
      'I found the golden claw deep inside Bleak Falls Barrow. Lucan Valerius will want it back at the Riverwood Trader, and the markings on its palm seemed to open the great door in the barrow.',
      'Thieves broke into the Riverwood Trader and took a golden dragon claw. Lucan Valerius asked me to get it back; the thieves were headed for Bleak Falls Barrow.',
      'Camilla Valerius offered to show me the way to the barrow.',
    ] },
  { id: '0x0002BA16', name: 'In My Time of Need', type: 'side', tracked: false, completed: false,
    objectives: one('Find the Redguard woman'), journal: ['Two Alik\'r warriors are looking for a Redguard woman.'] },
  { id: '0x0001A0FE', name: 'Forbidden Legend', type: 'side', tracked: false, completed: false,
    objectives: one('Find Gauldur\'s amulet fragments'), journal: ['I read about the amulet of Gauldur.'] },
  { id: '0x00079B7A', name: 'Delivery', type: 'misc', tracked: false, completed: false,
    objectives: [{ text: 'Deliver the note to Faendal', state: 'active' }, { text: 'Talk to Sven', state: 'active' }], journal: [] },
  { id: '0x00079B7B', name: 'Favors', type: 'misc', tracked: false, completed: false,
    objectives: [{ text: 'Bring firewood to Hod', state: 'active' }, { text: 'Find Gerdur\'s lost pickaxe', state: 'active' },
      { text: 'Collect the debt from Ulfberth', state: 'active' }, { text: 'Bring a Sabre Cat tooth to Temba', state: 'active' }], journal: [] },
  { id: '0x0003372B', name: 'Unbound', type: 'main', tracked: false, completed: true,
    objectives: [{ text: 'Escape Helgen', state: 'completed' }], journal: ['I escaped from Helgen with Ralof.'] },
]

// The Map tab's panels, after the Map / v3 design.
const MAP: MapInfo = {
  state: 'open',
  place: 'Riverwood',
  hold: 'Whiterun Hold',
  date: '17th of Last Seed',
  time: '2:40 PM',
  marker: { metres: 5200, direction: 'North', near: 'North of Riverwood' },
  counts: { discovered: 142, cleared: 37, fastTravel: 58 },
  keys: { click: 'Left click', placeMarker: 'Right click', playerPosition: 'F', localMap: 'L' },
}
const SELECTED: MapSelection = {
  id: '0x00016DE1',
  name: 'Bleak Falls Barrow',
  type: 'Nordic ruin',
  hold: 'Falkreath Hold',
  place: 'Bleak Falls Barrow',
  discovered: true,
  cleared: false,
  fastTravel: true,
  metres: 3100,
  direction: 'South-west',
}

export function createMockGame(fixture: Snapshot, { onSnapshot, onItems, onInventory, onQuests, onMagic, onSkills, onMap, onMapSelected }: BridgeHandlers) {
  const book = mockSpellbook()
  const trees = mockSkillTrees()
  const state = clone(fixture)
  // A level-up waiting, so the browser shows it (index.html#levelup opens Skills on it).
  state.levelUp ??= {
    pending: true,
    supported: true,
    nextLevel: state.player.level + 1,
    gain: 10,
    carryGain: 5,
    health: Math.round(state.vitals.health.max),
    magicka: Math.round(state.vitals.magicka.max),
    stamina: Math.round(state.vitals.stamina.max),
  }

  const favourites = new Set<string>()

  // Everything the mock player owns, per slot: equipped fixture items plus the spares.
  const owned = new Map<SlotId, Map<string, [SlotItem, number]>>()
  const own = (slot: SlotId, entry: SlotItem, count: number) => {
    if (!owned.has(slot)) owned.set(slot, new Map())
    owned.get(slot)!.set(entry.formId, [entry, count])
  }
  for (const [slot, equipped] of Object.entries(state.equipment) as [SlotId, SlotItem | null][]) {
    if (equipped) own(slot, equipped, 1)
  }
  for (const [slot, spares] of Object.entries(SPARE) as [SlotId, [SlotItem, number][]][]) {
    for (const [entry, count] of spares) own(slot, entry, count)
  }

  // Outfits, like plugin/src/Outfits.cpp: the active one is what is worn.
  const outfits: (Snapshot['equipment'] | null)[] = [null, null, null, null]

  const push = () => onSnapshot(clone(state))

  const extras = EXTRAS.map((extra) => ({ ...extra }))
  function inventory(): InventoryEntry[] {
    const seen = new Map<string, InventoryEntry>()
    for (const [slot, entries] of owned) {
      for (const [entry, count] of entries.values()) {
        if (seen.has(entry.formId) || entry.type === 'spell') continue
        const enchanted = entry.enchantment ? [{ name: entry.enchantment, element: 'holy' as const }] : []
        seen.set(entry.formId, {
          formId: entry.formId,
          name: entry.name,
          category: CATEGORY[entry.type],
          typeLabel: entry.type === 'weapon' || entry.type === 'ammo' ? (LABEL[slot] ?? 'Weapon') :
            entry.type === 'jewelry' ? (LABEL[slot] ?? 'Jewelry') :
            `${entry.type === 'clothing' ? 'Clothing' : entry.type === 'shield' ? 'Heavy Armor' : 'Light Armor'} · ${entry.type === 'shield' ? 'Shield' : (LABEL[slot] ?? 'Apparel')}`,
          count,
          worn: Object.values(state.equipment).some((worn) => worn?.formId === entry.formId),
          favorite: favourites.has(entry.formId),
          stats: {
            damage: statNumber(entry, 'Damage'),
            armor: statNumber(entry, 'Armor'),
            weight: statNumber(entry, 'Weight') ?? 0,
            value: statNumber(entry, 'Value') ?? 25,
          },
          enchantments: enchanted,
          rarity: enchanted.length ? 'rare' : 'common',
          description: entry.enchantment ?? null,
          thumb: entry.thumb ?? null,
        })
      }
    }
    for (const extra of extras) {
      if (extra.count <= 0) continue
      seen.set(extra.formId, {
        enchantments: [], rarity: 'common', ...extra, worn: false, favorite: favourites.has(extra.formId), thumb: null,
      })
    }
    return [...seen.values()]
  }
  const pushInventory = () => setTimeout(() => onInventory({ items: clone(inventory()) }), 30)

  return {
    handle(command: Command) {
      switch (command.type) {
        case 'ready':
          push()
          break
        case 'unequip':
          state.equipment[command.slot] = null
          push()
          break
        case 'equip': {
          const entry = command.slot ? owned.get(command.slot)?.get(command.formId) : undefined
          if (command.slot && entry) {
            state.equipment[command.slot] = entry[0]
            push()
          }
          break
        }
        case 'listItems': {
          const equippedId = state.equipment[command.slot]?.formId
          const items: InventoryItem[] = [...(owned.get(command.slot)?.values() ?? [])]
            .map(([entry, count]) => ({
              ...entry,
              count,
              equipped: entry.formId === equippedId,
              favorite: favourites.has(entry.formId),
            }))
            .sort((a, b) => a.name.localeCompare(b.name))
          // Answer a moment later, like the real round trip.
          setTimeout(() => onItems({ slot: command.slot, items: clone(items) }), 30)
          break
        }
        case 'switchOutfit': {
          const { active } = state.outfits
          if (command.index !== active && command.index >= 0 && command.index < outfits.length) {
            outfits[active] = clone(state.equipment)
            state.equipment = clone(outfits[command.index] ?? state.equipment)
            state.outfits = {
              active: command.index,
              defined: state.outfits.defined.map((was, i) => was || i === command.index),
              missing: 0,
            }
          }
          push()
          break
        }
        case 'favorite':
          if (!favourites.delete(command.formId)) favourites.add(command.formId)
          push()
          break
        case 'drop': {
          // Queued, as in game: the drop happens when the screen closes.
          state.dropping = [...(state.dropping ?? []), command.formId]
          for (const slot of Object.keys(state.equipment) as SlotId[]) {
            if (state.equipment[slot]?.formId === command.formId) state.equipment[slot] = null
          }
          push()
          break
        }
        case 'listMagic':
          setTimeout(() => onMagic(clone(book)), 30)
          break
        case 'equipMagic': {
          const spell = book.spells.find((s) => s.id === command.formId)
          if (spell && spell.known && command.where !== 'voice') {
            for (const other of book.spells) {
              if (other.hand === command.where) other.hand = null
            }
            spell.hand = spell.hand && spell.hand !== command.where ? 'both' : command.where
          }
          for (const item of [...book.powers, ...book.shouts]) item.equipped = item.id === command.formId
          push()
          break
        }
        case 'favoriteMagic': {
          const item = [...book.spells, ...book.powers, ...book.shouts].find((s) => s.id === command.formId)
          if (item) item.favorite = !item.favorite
          push()
          break
        }
        case 'listSkills':
          setTimeout(() => onSkills(clone(trees)), 30)
          break
        case 'unlockPerk': {
          const perk = trees.skills.flatMap((s) => s.perks).find((p) => p.id === command.formId)
          if (perk && perk.available && trees.perkPoints > 0) {
            perk.rank++
            trees.perkPoints--
            perk.available = perk.rank < perk.ranks && trees.perkPoints > 0
          }
          push()
          break
        }
        case 'listQuests':
          setTimeout(() => onQuests({ quests: clone(QUESTS) }), 30)
          break
        case 'trackQuest': {
          const quest = QUESTS.find((q) => q.id === command.questId)
          if (quest) quest.tracked = !quest.tracked
          break
        }
        case 'listInventory':
          pushInventory()
          break
        case 'use': {
          const extra = extras.find((e) => e.formId === command.formId)
          if (extra) {
            if (extra.category === 'potions' || extra.category === 'food' || extra.category === 'ingredients') extra.count--
          } else {
            for (const [slot, entries] of owned) {
              const entry = entries.get(command.formId)
              if (!entry) continue
              state.equipment[slot] = state.equipment[slot]?.formId === command.formId ? null : entry[0]
              break
            }
          }
          push()
          pushInventory()
          break
        }
        case 'renameOutfit':
          state.outfits.names ??= ['', '', '', '']
          state.outfits.names[command.index] = command.name
          setTimeout(push, 30)
          break
        case 'textEntry':
          break
        case 'tab':
        case 'listMap':
          if (command.type === 'listMap' || command.tab === 'Map') {
            setTimeout(() => onMap(clone(MAP)), 30)
            setTimeout(() => onMapSelected(clone(SELECTED)), 60)
          }
          break
        case 'levelUp': {
          const level = state.levelUp
          if (level?.pending) {
            level[command.attribute] += level.gain
            const vital = state.vitals[command.attribute]
            vital.max += level.gain
            vital.current += level.gain
            if (command.attribute === 'stamina') state.player.carryWeight.max += level.carryGain
            state.player.level = level.nextLevel
            level.nextLevel++
            state.player.xpProgress = 0.12
            level.pending = false
            trees.perkPoints++
          }
          setTimeout(push, 30)
          break
        }
        case 'close':
          break
      }
    },
  }
}
