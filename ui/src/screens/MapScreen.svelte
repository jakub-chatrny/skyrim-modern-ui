<script lang="ts">
  // Figma "Map / v3" (node 67:4443). The world map is the game's own MapMenu,
  // opened under the page by the plugin while this tab shows: the map's area
  // here is left transparent, and the panels sit over it. The game's map takes
  // the mouse and its own keys meanwhile; Q / E and the toggle key still reach
  // the page through the plugin.
  import type { Bridge, MapInfo, MapSelection, Quest, QuestLog, Snapshot } from '../bridge/types'
  import Hotkey from '../components/Hotkey.svelte'
  import TopBar, { type MainTab, nextTab, type StatusPart } from '../components/TopBar.svelte'
  import { attachNavigation } from '../lib/navigation'

  let {
    snapshot,
    map,
    selection,
    log,
    bridge,
    mock,
    ontab,
  }: {
    snapshot: Snapshot
    map: MapInfo | null
    selection: MapSelection | null
    log: QuestLog | null
    bridge: Bridge
    mock: boolean
    ontab: (tab: MainTab) => void
  } = $props()

  const CANVAS_WIDTH = 2507
  const CANVAS_HEIGHT = 1511
  let viewport = $state({ width: window.innerWidth, height: window.innerHeight })
  const scale = $derived(Math.min(viewport.width / CANVAS_WIDTH, viewport.height / CANVAS_HEIGHT))
  const offsetX = $derived((viewport.width - CANVAS_WIDTH * scale) / 2)
  const offsetY = $derived((viewport.height - CANVAS_HEIGHT * scale) / 2)

  $effect(() => {
    bridge.send({ type: 'listMap' })
    bridge.send({ type: 'listQuests' })
  })

  const statusLine = $derived<StatusPart[]>(
    [
      { text: map?.hold ?? map?.place ?? '', tone: 'primary' as const },
      { text: map?.date ?? '' },
      { text: map?.time ?? '' },
    ].filter((part) => part.text),
  )

  // Tracked quests with where their current objective points.
  const tracked = $derived(
    (log?.quests ?? [])
      .filter((q) => q.tracked && !q.completed)
      .map((quest) => ({ quest, objective: quest.objectives.find((o) => o.state === 'active') ?? null }))
      .slice(0, 4),
  )
  const targetOf = (quest: Quest) => quest.objectives.find((o) => o.state === 'active' && o.target)?.target ?? null
  // Quests whose objective is at the selected place.
  const questsHere = $derived(
    selection
      ? tracked.filter(({ quest }) => {
          const target = targetOf(quest)
          return !!target && (target.place === selection.place || target.place === selection.name)
        })
      : [],
  )

  const SHORT: Record<string, string> = {
    North: 'N', 'North-east': 'NE', East: 'E', 'South-east': 'SE', South: 'S', 'South-west': 'SW', West: 'W', 'North-west': 'NW',
  }
  function distance(metres: number | undefined): string {
    if (metres === undefined) return ''
    return metres < 1000 ? `${Math.round(metres)} m` : `${(metres / 1000).toFixed(1)} km`
  }
  const bearing = (b: { metres?: number; direction?: string } | null | undefined) =>
    b && b.metres !== undefined ? `${distance(b.metres)} ${SHORT[b.direction ?? ''] ?? ''}`.trim() : ''

  let canvas = $state<HTMLElement>()
  $effect(() => {
    if (!canvas) return
    return attachNavigation(canvas, {
      onShoulder: (step) => ontab(nextTab('Map', step)),
      hotkeys: {
        q: () => ontab(nextTab('Map', -1)),
        e: () => ontab(nextTab('Map', 1)),
      },
    })
  })

  const keys = $derived(map?.keys ?? {})
  const closed = $derived(map?.state === 'unavailable')
</script>

<svelte:window onresize={() => (viewport = { width: window.innerWidth, height: window.innerHeight })} />

<div class="viewport">
  <div
    class="canvas"
    bind:this={canvas}
    style="transform: translate({offsetX}px, {offsetY}px) scale({scale}); width: {CANVAS_WIDTH}px; height: {CANVAS_HEIGHT}px;"
  >
    <TopBar player={snapshot.player} levelUp={snapshot.levelUp} active="Map" {ontab} {statusLine} />

    <main>
      <!-- The game's map shows through this box; everything around it is shaded. -->
      <div class="hole" class:closed class:mock={mock && !closed}>
        <span class="shade shade-top"></span>
        <span class="shade shade-bottom"></span>
        <span class="shade shade-left"></span>
        <span class="shade shade-right"></span>

        {#if mock && !closed}
          <p class="mock-note">The game's world map shows here</p>
        {/if}

        {#if closed}
          <div class="message">
            <p class="message-title">The map can't be opened here</p>
            <p class="read">The game keeps its map closed in this place. Try again outside.</p>
          </div>
        {:else if !map || map.state === 'opening'}
          <p class="opening">Opening the map…</p>
        {/if}

        {#if map && !closed}
          <section class="panel left">
            <p class="label">Tracked quests</p>
            {#if tracked.length}
              {#each tracked as { quest, objective }}
                {@const target = targetOf(quest)}
                {@const here = questsHere.some((q) => q.quest.id === quest.id)}
                <div class="quest" class:here>
                  <span class="chevron" aria-hidden="true">
                    <svg width="12" height="12" viewBox="0 0 12 12"><path d="M1.5 2.5 6 9.5l4.5-7" fill="none" stroke="currentColor" stroke-width="1.6" /></svg>
                  </span>
                  <div class="quest-text">
                    <p class="quest-name">{quest.name}</p>
                    {#if objective}<p class="quest-objective">{objective.text}</p>{/if}
                  </div>
                  {#if target && bearing(target)}<p class="quest-distance">{bearing(target)}</p>{/if}
                </div>
              {/each}
            {:else}
              <p class="none">No quest is tracked. Track one on the Quests tab.</p>
            {/if}

            <p class="label second">Your marker</p>
            {#if map.marker}
              <div class="marker-row">
                <span class="pin" aria-hidden="true">
                  <svg width="16" height="20" viewBox="0 0 16 20"><path d="M8 19s6-6.2 6-11A6 6 0 0 0 2 8c0 4.8 6 11 6 11Z" fill="none" stroke="currentColor" stroke-width="1.6" /><circle cx="8" cy="8" r="2" fill="currentColor" /></svg>
                </span>
                <p class="marker-text">{map.marker.near ?? 'Placed on the map'}</p>
                {#if bearing(map.marker)}<p class="quest-distance">{bearing(map.marker)}</p>{/if}
              </div>
            {:else}
              <p class="none">None placed{keys.placeMarker ? ` (${keys.placeMarker} on the map)` : ''}.</p>
            {/if}

            {#if map.counts}
              <div class="counts">
                <div class="count"><p class="count-label">Discovered</p><p class="count-value">{map.counts.discovered}</p></div>
                <div class="count"><p class="count-label">Cleared</p><p class="count-value">{map.counts.cleared}</p></div>
                <div class="count"><p class="count-label">Fast travel</p><p class="count-value">{map.counts.fastTravel}</p></div>
              </div>
            {/if}
          </section>

          {#if selection}
            {#key selection.id}
            <section class="panel right">
              <p class="label">Selected</p>
              <p class="place-name">{selection.name}</p>
              {#if selection.type || selection.hold}
                <p class="place-kind">{[selection.type, selection.hold].filter(Boolean).join('  ·  ')}</p>
              {/if}
              <div class="chips">
                {#if selection.discovered}<span class="chip">Discovered</span>{/if}
                {#if selection.cleared === true}<span class="chip good">Cleared</span>{/if}
                {#if selection.cleared === false}<span class="chip warn">Not cleared</span>{/if}
                {#if selection.fastTravel}<span class="chip good">Fast travel</span>{/if}
              </div>
              <!-- Rebuilt per marker: Ultralight left old glyphs behind when only the text changed. -->
              {#if bearing(selection)}
                {#key selection.id}
                <div class="distance-box">
                  <span class="pin" aria-hidden="true">
                    <svg width="16" height="20" viewBox="0 0 16 20"><path d="M8 19s6-6.2 6-11A6 6 0 0 0 2 8c0 4.8 6 11 6 11Z" fill="none" stroke="currentColor" stroke-width="1.6" /><circle cx="8" cy="8" r="2" fill="currentColor" /></svg>
                  </span>
                  <div>
                    <p class="distance-main">{distance(selection.metres)}<span class="sep">·</span>{selection.direction}</p>
                    <p class="distance-sub">From you</p>
                  </div>
                </div>
                {/key}
              {/if}
              {#if questsHere.length}
                <p class="label second">Quests here</p>
                {#each questsHere as { quest, objective }}
                  <div class="quest">
                    <div class="quest-text">
                      <p class="quest-name">{quest.name}</p>
                      {#if objective}<p class="quest-objective">{objective.text}</p>{/if}
                    </div>
                  </div>
                {/each}
              {/if}
              {#if (selection.fastTravel && keys.click) || keys.placeMarker}
                <div class="panel-keys">
                  {#if selection.fastTravel && keys.click}<Hotkey key={keys.click} action="Fast travel" />{/if}
                  {#if keys.placeMarker}<Hotkey key={keys.placeMarker} action="Marker" />{/if}
                </div>
              {/if}
            </section>
            {/key}
          {/if}
        {/if}
      </div>
    </main>

    <footer>
      {#if !closed}
        <Hotkey key="Scroll" action="Zoom" />
        {#if keys.click}<Hotkey key={keys.click} action="Fast travel" />{/if}
        {#if keys.placeMarker}<Hotkey key={keys.placeMarker} action="Marker" />{/if}
        {#if keys.playerPosition}<Hotkey key={keys.playerPosition} action="Find player" />{/if}
        {#if keys.localMap}<Hotkey key={keys.localMap} action="Local map" />{/if}
      {/if}
      <Hotkey key="Q E" action="Tabs" />
      <Hotkey key={snapshot.toggleKey ?? 'F4'} action="Close" />
    </footer>
  </div>
</div>

<style>
  /* No background: the game's map is under the page. The shades around the
     hole cover the rest. */
  .viewport {
    position: fixed;
    top: 0;
    left: 0;
    width: 100%;
    height: 100%;
    overflow: hidden;
  }
  .canvas {
    position: absolute;
    top: 0;
    left: 0;
    transform-origin: 0 0;
    display: flex;
    flex-direction: column;
    padding: 32px 40px;
  }
  p {
    margin: 0;
  }
  main {
    display: flex;
    flex: 1 1 0;
    min-height: 0;
    margin-top: 32px;
  }

  .hole {
    position: relative;
    flex: 1 1 0;
    border: 1px solid var(--border-subtle);
    border-radius: 12px;
    /* Fills the corners outside the rounded border. */
    box-shadow: 0 0 0 14px #070b10;
  }
  .hole.closed {
    background: #070b10;
  }
  /* In the browser there is no game map: a stand-in. */
  .hole.mock {
    background: linear-gradient(160deg, #3b4b52 0%, #5d6e70 35%, #8b9a99 60%, #c9d3d3 100%);
  }
  .mock-note {
    position: absolute;
    left: 50%;
    bottom: 40px;
    transform: translateX(-50%);
    font-family: var(--font-medium);
    font-size: 22px;
    color: rgba(7, 11, 16, 0.6);
  }
  .shade {
    position: absolute;
    z-index: -1;
    background: #070b10;
    pointer-events: none;
  }
  .shade-top {
    bottom: 100%;
    left: -10000px;
    right: -10000px;
    height: 10000px;
  }
  .shade-bottom {
    top: 100%;
    left: -10000px;
    right: -10000px;
    height: 10000px;
  }
  .shade-left {
    top: 0;
    bottom: 0;
    right: 100%;
    width: 10000px;
  }
  .shade-right {
    top: 0;
    bottom: 0;
    left: 100%;
    width: 10000px;
  }

  .opening {
    position: absolute;
    top: 50%;
    left: 50%;
    transform: translate(-50%, -50%);
    font-family: var(--font-medium);
    font-size: 24px;
    color: var(--text-dim);
  }
  .message {
    position: absolute;
    top: 50%;
    left: 50%;
    width: 760px;
    transform: translate(-50%, -50%);
    text-align: center;
  }
  .message-title {
    margin-bottom: 12px;
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 40px;
    color: var(--text-primary);
  }

  .panel {
    position: absolute;
    top: 32px;
    padding: 28px;
    background: rgba(10, 22, 32, 0.88);
    border: 1px solid var(--border-subtle);
    border-radius: 12px;
  }
  .panel.left {
    left: 32px;
    width: 540px;
  }
  .panel.right {
    right: 32px;
    width: 580px;
  }
  .label {
    margin-bottom: 14px;
    font-family: var(--font-condensed-medium);
    font-weight: 500;
    font-size: 19px;
    letter-spacing: 0.76px;
    text-transform: uppercase;
    color: var(--text-dim);
  }
  .label.second {
    margin-top: 26px;
  }
  .none {
    font-family: var(--font-medium);
    font-size: 21px;
    color: var(--text-faint);
  }

  .quest {
    display: flex;
    align-items: flex-start;
    padding: 14px 16px;
    border: 1px solid var(--border-subtle);
    border-radius: 8px;
    background: rgba(7, 11, 16, 0.4);
  }
  .quest + .quest {
    margin-top: 12px;
  }
  .quest.here {
    border-color: var(--text-dim);
    background: rgba(28, 48, 66, 0.6);
  }
  .chevron {
    width: 12px;
    margin: 6px 14px 0 0;
    color: var(--text-muted);
  }
  .quest-text {
    flex: 1 1 0;
    min-width: 0;
  }
  .quest-name {
    font-family: var(--font-read);
    font-size: 24px;
    line-height: 1.3;
    color: var(--text-primary);
  }
  .quest-objective {
    margin-top: 4px;
    font-family: var(--font-medium);
    font-size: 19px;
    line-height: 1.35;
    color: var(--text-muted);
  }
  .quest-distance {
    margin-left: 16px;
    font-family: var(--font-condensed);
    font-weight: 700;
    font-size: 20px;
    white-space: nowrap;
    color: var(--text-secondary);
  }

  .marker-row {
    display: flex;
    align-items: center;
  }
  .pin {
    width: 16px;
    margin-right: 14px;
    color: var(--text-muted);
  }
  .marker-text {
    flex: 1 1 0;
    font-family: var(--font-medium);
    font-size: 22px;
    color: var(--text-secondary);
  }

  .counts {
    display: flex;
    margin-top: 26px;
  }
  .count {
    flex: 1 1 0;
    padding: 12px 14px;
    border: 1px solid var(--border-subtle);
    border-radius: 8px;
    background: rgba(7, 11, 16, 0.4);
  }
  .count + .count {
    margin-left: 12px;
  }
  .count-label {
    font-family: var(--font-condensed-medium);
    font-size: 16px;
    letter-spacing: 0.64px;
    text-transform: uppercase;
    color: var(--text-dim);
  }
  .count-value {
    margin-top: 4px;
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 32px;
    color: var(--text-primary);
  }

  .place-name {
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 44px;
    line-height: 1.15;
    color: var(--text-primary);
  }
  .place-kind {
    margin-top: 8px;
    font-family: var(--font-condensed-medium);
    font-size: 18px;
    letter-spacing: 0.72px;
    text-transform: uppercase;
    color: var(--text-dim);
  }
  .chips {
    display: flex;
    margin-top: 18px;
  }
  .chip {
    padding: 3px 10px;
    font-family: var(--font-medium);
    font-size: 18px;
    color: var(--text-secondary);
    border: 1px solid var(--border-default);
    border-radius: 4px;
  }
  .chip + .chip {
    margin-left: 8px;
  }
  .chip.good {
    color: var(--positive);
    border-color: rgba(127, 214, 194, 0.45);
  }
  .chip.warn {
    color: var(--health);
    border-color: rgba(226, 99, 110, 0.45);
  }
  .distance-box {
    display: flex;
    align-items: center;
    margin-top: 22px;
    padding: 14px 18px;
    border: 1px solid var(--border-subtle);
    border-radius: 8px;
    background: rgba(7, 11, 16, 0.4);
  }
  .distance-main {
    font-family: var(--font-condensed);
    font-weight: 700;
    font-size: 22px;
    color: var(--text-primary);
  }
  .distance-sub {
    margin-top: 2px;
    font-family: var(--font-medium);
    font-size: 18px;
    color: var(--text-muted);
  }
  .sep {
    margin: 0 10px;
    color: var(--text-dim);
  }
  .panel-keys {
    display: flex;
    margin-top: 22px;
  }
  .panel-keys > :global(* + *) {
    margin-left: 24px;
  }

  footer {
    display: flex;
    align-items: flex-end;
    justify-content: flex-end;
    height: 36px;
    margin-top: 32px;
  }
  footer > :global(* + *) {
    margin-left: 28px;
  }
</style>
