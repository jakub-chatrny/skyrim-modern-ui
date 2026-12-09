<script lang="ts">
  import { connect } from './bridge'
  import type { Inventory, ItemList, MapInfo, MapSelection, QuestLog, SkillTrees, Snapshot, Spellbook } from './bridge/types'
  import type { MainTab } from './components/TopBar.svelte'
  import CharacterScreen from './screens/CharacterScreen.svelte'
  import InventoryScreen from './screens/InventoryScreen.svelte'
  import MagicScreen from './screens/MagicScreen.svelte'
  import MapScreen from './screens/MapScreen.svelte'
  import QuestsScreen from './screens/QuestsScreen.svelte'
  import SkillsScreen from './screens/SkillsScreen.svelte'

  let snapshot = $state<Snapshot | null>(null)
  let itemList = $state<ItemList | null>(null)
  let inventory = $state<Inventory | null>(null)
  let questLog = $state<QuestLog | null>(null)
  let spellbook = $state<Spellbook | null>(null)
  let skillTrees = $state<SkillTrees | null>(null)
  let mapInfo = $state<MapInfo | null>(null)
  let mapSelection = $state<MapSelection | null>(null)
  let mock = $state(false)
  // Kept while the screen is closed: it opens on the tab it was left on.
  // In a browser, index.html#map, #inventory, #quests, #magic or #skills opens on that tab.
  const HASH_TABS: Record<string, MainTab> = {
    '#map': 'Map',
    '#inventory': 'Inventory',
    '#quests': 'Quests',
    '#magic': 'Magic',
    '#skills': 'Skills',
  }
  let tab = $state<MainTab>(HASH_TABS[location.hash] ?? 'Character')

  // The plugin sends a snapshot when a save loads, while the page is still
  // hidden. Lay the page out and decode its pictures then, so the first open
  // has less to do.
  let warmed = false
  function warmUp() {
    if (warmed) return
    warmed = true
    setTimeout(() => {
      const started = performance.now()
      document.body.getBoundingClientRect()
      for (const image of Array.from(document.images)) image.decode?.().catch(() => {})
      console.log(`[ui] page laid out ahead of time in ${Math.round(performance.now() - started)} ms`)
    }, 0)
  }

  const bridge = connect({
    onSnapshot(next) {
      snapshot = next
      mock = bridge.mock
      warmUp()
    },
    onItems(list) {
      itemList = list
    },
    onInventory(next) {
      inventory = next
    },
    onQuests(next) {
      questLog = next
    },
    onMagic(next) {
      spellbook = next
    },
    onSkills(next) {
      skillTrees = next
    },
    onMap(next) {
      mapInfo = next
    },
    onMapSelected(next) {
      mapSelection = next
    },
  })
  // The plugin opens the game's map under the page while the Map tab shows.
  if (HASH_TABS[location.hash] === 'Map') bridge.send({ type: 'tab', tab: 'Map' })

  function ontab(next: MainTab) {
    console.log(`[ui] tab: ${next}`)
    if (next !== tab) bridge.send({ type: 'tab', tab: next })
    if (next !== 'Map') mapSelection = null
    tab = next
  }

  // No key handling here on purpose: opening and closing is the plugin's
  // toggle key only (Tab by default). Esc is left alone for now.
</script>

{#if snapshot}
  {#if tab === 'Map'}
    <MapScreen {snapshot} map={mapInfo} selection={mapSelection} log={questLog} {bridge} {mock} {ontab} />
  {:else if tab === 'Magic'}
    <MagicScreen {snapshot} book={spellbook} {bridge} {ontab} />
  {:else if tab === 'Skills'}
    <SkillsScreen {snapshot} trees={skillTrees} {bridge} {ontab} />
  {:else if tab === 'Quests'}
    <QuestsScreen {snapshot} log={questLog} {bridge} {mock} {ontab} />
  {:else if tab === 'Inventory'}
    <InventoryScreen {snapshot} {inventory} {bridge} {mock} {ontab} />
  {:else}
    <CharacterScreen {snapshot} {itemList} {bridge} {mock} {ontab} />
  {/if}
{/if}
