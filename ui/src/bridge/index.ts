import fixture from '../../../shared/fixtures/character.json'
import { createMockGame } from './mock'
import type { Bridge, Command, Inventory, ItemList, MapInfo, MapSelection, QuestLog, SkillTrees, Snapshot, Spellbook } from './types'

// Contract with the SKSE plugin (plugin/src/CharacterMenu.cpp):
//   plugin -> UI : window.smuiReceive(json)   Snapshot as a JSON string
//   plugin -> UI : window.smuiItems(json)     ItemList, the answer to `listItems`
//   plugin -> UI : window.smuiInventory(json) Inventory, the answer to `listInventory`
//   plugin -> UI : window.smuiQuests(json)    QuestLog, the answer to `listQuests`
//   plugin -> UI : window.smuiMagic(json)     Spellbook, the answer to `listMagic`
//   plugin -> UI : window.smuiSkills(json)    SkillTrees, the answer to `listSkills`
//   plugin -> UI : window.smuiMap(json)       MapInfo, on the Map tab and as the answer to `listMap`
//   plugin -> UI : window.smuiMapSelected(json) MapSelection or null, as the game's map selects markers
//   UI -> plugin : window.smuiCommand(json)   Command as a JSON string
// Prisma UI injects smuiCommand (RegisterJSListener); outside the game it is
// missing and a small mock game answers from the fixture instead.
declare global {
  interface Window {
    smuiReceive?: (json: string) => void
    smuiItems?: (json: string) => void
    smuiInventory?: (json: string) => void
    smuiQuests?: (json: string) => void
    smuiMagic?: (json: string) => void
    smuiSkills?: (json: string) => void
    smuiMap?: (json: string) => void
    smuiMapSelected?: (json: string) => void
    smuiCommand?: (json: string) => void
  }
}

const inGame = () => typeof window.smuiCommand === 'function'

/** How long to wait for the plugin before falling back to the fixture. */
const MOCK_FALLBACK_MS = 300

export interface BridgeHandlers {
  onSnapshot: (snapshot: Snapshot) => void
  onItems: (list: ItemList) => void
  onInventory: (inventory: Inventory) => void
  onQuests: (log: QuestLog) => void
  onMagic: (book: Spellbook) => void
  onSkills: (trees: SkillTrees) => void
  onMap: (map: MapInfo) => void
  onMapSelected: (selection: MapSelection | null) => void
}

export function connect(handlers: BridgeHandlers): Bridge {
  const { onSnapshot, onItems, onInventory, onQuests, onMagic, onSkills, onMap, onMapSelected } = handlers
  let received = false
  const mockGame = createMockGame(fixture as Snapshot, handlers)

  const bridge = {
    mock: false,
    send(command: Command) {
      if (inGame()) {
        window.smuiCommand!(JSON.stringify(command))
      } else {
        console.log('[mock bridge] command', command)
        if (bridge.mock) mockGame.handle(command)
      }
    },
  }

  window.smuiReceive = (json) => {
    received = true
    const snapshot = JSON.parse(json) as Snapshot
    console.log('[bridge] snapshot received for ' + snapshot.player.name)
    onSnapshot(snapshot)
  }
  window.smuiItems = (json) => {
    const list = JSON.parse(json) as ItemList
    console.log(`[bridge] ${list.items.length} item(s) for ${list.slot}`)
    onItems(list)
  }

  window.smuiInventory = (json) => {
    const inventory = JSON.parse(json) as Inventory
    console.log(`[bridge] inventory: ${inventory.items.length} item(s)`)
    onInventory(inventory)
  }

  window.smuiQuests = (json) => {
    const log = JSON.parse(json) as QuestLog
    console.log(`[bridge] quests: ${log.quests.length}`)
    onQuests(log)
  }

  window.smuiMagic = (json) => onMagic(JSON.parse(json) as Spellbook)
  window.smuiSkills = (json) => onSkills(JSON.parse(json) as SkillTrees)
  window.smuiMap = (json) => onMap(JSON.parse(json) as MapInfo)
  window.smuiMapSelected = (json) => onMapSelected(JSON.parse(json) as MapSelection | null)

  bridge.send({ type: 'ready' })

  setTimeout(() => {
    if (received || inGame()) return
    bridge.mock = true
    mockGame.handle({ type: 'ready' })
  }, MOCK_FALLBACK_MS)

  return bridge
}
