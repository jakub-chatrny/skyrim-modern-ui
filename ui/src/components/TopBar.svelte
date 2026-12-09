<script module lang="ts">
  export type MainTab = 'Map' | 'Quests' | 'Character' | 'Inventory' | 'Magic' | 'Skills'

  // The tabs, in the top bar's order; Q / E step through them.
  const WORKING: MainTab[] = ['Map', 'Quests', 'Character', 'Inventory', 'Magic', 'Skills']
  export function nextTab(from: MainTab, step: -1 | 1): MainTab {
    return WORKING[(WORKING.indexOf(from) + step + WORKING.length) % WORKING.length]
  }
</script>

<script lang="ts">
  // Figma "v3/Header" and the v3 subheader row, shared by every tab: a 3 x 2
  // grid.
  // Row 1: name, Q / tabs / E, counters (dragon souls, gold, carry weight).
  // Row 2: level + XP bar, A / submenu / D, and a status line about the tab.
  // Each screen passes its own submenu and status. Hotkeys are handled by the
  // screens.
  import type { Snippet } from 'svelte'
  import coinIcon from '../assets/design/icon-coin-small.svg'
  import dragonHead from '../assets/design/inventory/dragon-head.svg'
  import weightIcon from '../assets/design/inventory/stat-weight.svg'
  import type { LevelUpInfo, Snapshot } from '../bridge/types'
  import Hotkey from './Hotkey.svelte'

  export type StatusPart = { text: string; tone?: 'primary' | 'muted' | 'accent' | 'warn' }

  let {
    player,
    levelUp,
    active,
    ontab,
    submenu,
    status,
    statusLine,
  }: {
    player: Snapshot['player']
    /** A waiting level-up turns the XP bar gold and says so. */
    levelUp?: LevelUpInfo
    active: MainTab
    ontab?: (tab: MainTab) => void
    submenu?: Snippet
    /** Row 2, right, free-form. Prefer statusLine. */
    status?: Snippet
    /** Row 2, right: parts joined by "·" ("2 tracked · 11 active"). */
    statusLine?: StatusPart[]
  } = $props()

  const carry = $derived(player.carryWeight)
  const carryFraction = $derived(carry.max > 0 ? Math.max(0, Math.min(1, carry.current / carry.max)) : 0)
  const gold = $derived(String(player.gold).replace(/\B(?=(\d{3})+(?!\d))/g, ' '))

  const tabs = WORKING
  const working = (tab: string): tab is MainTab => (WORKING as string[]).includes(tab)
  const levelReady = $derived(!!levelUp?.pending)
</script>

<header class="menu">
  <p class="name">{player.name}</p>

  <nav class="tabs">
    <Hotkey key="Q" />
    {#each tabs as tab}
      <span
        class="tab"
        class:active={tab === active}
        role="button"
        tabindex="-1"
        onclick={() => working(tab) && ontab?.(tab)}
        onkeydown={() => {}}
      >
        {tab}
      </span>
    {/each}
    <Hotkey key="E" />
  </nav>

  <div class="counters">
    <span class="counter">
      <span class="icon"><img alt="Dragon souls" src={dragonHead} width="22" height="22" /></span>
      <span class="number souls">{player.dragonSouls}</span>
    </span>
    <span class="counter">
      <span class="icon"><img alt="Gold" src={coinIcon} width="18" height="17" /></span>
      <span class="number gold">{gold}</span>
    </span>
    <span class="counter">
      <span class="icon"><img alt="Carry weight" src={weightIcon} width="16" height="16" /></span>
      <span class="carry-bar"><span class="carry-fill" style="width: {carryFraction * 96}px"></span></span>
      <span class="number">{Math.round(carry.current)} / {Math.round(carry.max)}</span>
    </span>
  </div>

  <div class="level">
    <p class="level-text"><span class="level-number">{player.level}</span><span class="level-label">Level</span></p>
    <div class="progress" class:ready={levelReady}>
      <div class="fill" style="width: {levelReady ? 100 : Math.max(0, Math.min(1, player.xpProgress)) * 100}%"></div>
    </div>
    {#if levelReady}
      <span
        class="level-up"
        role="button"
        tabindex="-1"
        onclick={() => ontab?.('Skills')}
        onkeydown={() => {}}>Level up</span>
    {/if}
  </div>

  {#if submenu}
    <div class="submenu">
      {@render submenu()}
    </div>
  {/if}

  {#if statusLine?.length}
    <p class="status status-line">
      {#each statusLine as part, index}
        {#if index > 0}<span class="sep">·</span>{/if}
        <span class="part {part.tone ?? 'muted'}">{part.text}</span>
      {/each}
    </p>
  {:else if status}
    <div class="status">{@render status()}</div>
  {/if}
</header>

<style>
  /* Row 1 is the v3 header (56 high); row 2 the subheader (14 above, a
     40-high row). The screens keep 32 below it, as the design's subheader. */
  .menu {
    display: grid;
    grid-template-columns: 1fr auto 1fr;
    grid-template-rows: 56px 40px;
    row-gap: 14px;
    width: 100%;
    height: 119px;
    flex-shrink: 0;
  }

  .name {
    grid-column: 1;
    grid-row: 1;
    align-self: center;
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 40px;
    line-height: normal;
    white-space: nowrap;
    color: var(--text-primary);
  }

  .tabs {
    grid-column: 2;
    grid-row: 1;
    align-self: center;
    display: flex;
    align-items: center;
  }
  .tabs > :global(* + *) {
    margin-left: 44px;
  }
  .tab {
    display: block;
    padding-bottom: 6px;
    border-bottom: 3px solid transparent;
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 34px;
    line-height: normal;
    letter-spacing: 0.68px;
    text-transform: uppercase;
    white-space: nowrap;
    color: var(--text-dim);
  }
  .tab.active {
    color: var(--text-primary);
    border-bottom-color: var(--text-primary);
  }

  .counters {
    grid-column: 3;
    grid-row: 1;
    align-self: center;
    display: flex;
    align-items: center;
    justify-content: flex-end;
  }
  .counter {
    display: flex;
    align-items: center;
  }
  .counter + .counter {
    margin-left: 28px;
  }
  .counter > * + * {
    margin-left: 8px;
  }
  .icon {
    display: flex;
    align-items: center;
    justify-content: center;
    width: 24px;
    height: 24px;
  }
  .icon img {
    display: block;
  }
  .number {
    font-family: var(--font-condensed);
    font-weight: 700;
    font-size: 22px;
    line-height: normal;
    white-space: nowrap;
    color: var(--text-primary);
  }
  .souls {
    color: var(--text-muted);
  }
  .gold {
    color: var(--gold);
  }
  .carry-bar {
    position: relative;
    display: block;
    width: 96px;
    height: 6px;
    border-radius: 3px;
    background: var(--bg-glow);
    overflow: hidden;
  }
  .carry-fill {
    position: absolute;
    top: 0;
    left: 0;
    height: 6px;
    background: var(--positive);
  }

  .level {
    grid-column: 1;
    grid-row: 2;
    align-self: center;
    display: flex;
    align-items: center;
  }
  .level-text {
    display: flex;
    align-items: baseline;
    width: 100px;
    margin-right: 16px;
    white-space: nowrap;
    line-height: normal;
  }
  .level-number {
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 27px;
    letter-spacing: 0.54px;
    color: var(--text-primary);
  }
  .level-label {
    margin-left: 8px;
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 23px;
    color: var(--text-muted);
  }
  .level-up {
    margin-left: 14px;
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 23px;
    line-height: normal;
    white-space: nowrap;
    color: var(--gold);
    cursor: pointer;
  }
  .progress.ready .fill {
    background: var(--gold);
  }
  .progress {
    width: 240px;
    height: 8px;
    border-radius: 4px;
    background: var(--bg-glow);
    overflow: hidden;
  }
  .fill {
    height: 100%;
    border-radius: 4px;
    background-image: linear-gradient(
      90deg,
      rgba(184, 222, 241, 0.85) 0%,
      rgba(120, 201, 228, 0.85) 24.519%,
      rgba(116, 141, 198, 0.85) 53.365%,
      rgba(83, 94, 148, 0.85) 100%
    );
  }

  .status {
    grid-column: 3;
    grid-row: 2;
    align-self: center;
    justify-self: end;
    position: relative;
    z-index: 1;
  }
  .status-line {
    display: flex;
    align-items: center;
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 23px;
    line-height: normal;
    white-space: nowrap;
  }
  .status-line > * + * {
    margin-left: 12px;
  }
  .sep {
    color: var(--text-dim);
  }
  .part.muted {
    color: var(--text-muted);
  }
  .part.primary {
    color: var(--text-primary);
  }
  .part.accent {
    color: var(--accent);
  }
  .part.warn {
    color: var(--legendary);
  }
  /* Across the whole bar, centred: the submenu's width (outfits or item
     categories) must not move the main tabs above it. Items 28 apart, the
     A / D keys included. */
  .submenu {
    position: relative;
    grid-column: 1 / -1;
    grid-row: 2;
    align-self: center;
    justify-self: center;
    display: flex;
    align-items: center;
    justify-content: center;
  }
  .submenu > :global(* + *) {
    margin-left: 28px;
  }
</style>
