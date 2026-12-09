<script lang="ts">
  // Figma node 28:3620 "Magic / Iter 1" (file Skyrim-Modern-UI), at the
  // design's pixel sizes on the shared 2507 x 1511 canvas. A school's spells
  // as a tree: tiers (Novice .. Master) across, lines (Fire, Frost, ...) down,
  // known spells solid, the rest dashed; details on the right. Powers and
  // Shouts (not in the design yet) use the same cards in a plain grid.
  import type { Bridge, Power, School, Shout, Snapshot, Spell, Spellbook } from '../bridge/types'
  import Glyph from '../components/Glyph.svelte'
  import Hotkey from '../components/Hotkey.svelte'
  import SubmenuItem from '../components/SubmenuItem.svelte'
  import TopBar, { type MainTab, nextTab } from '../components/TopBar.svelte'
  import {
    alpha,
    CATEGORIES,
    LINES,
    type MagicCategory,
    powerIcon,
    schoolOf,
    shoutIcon,
    spellIcon,
    TIERS,
  } from '../lib/magic'
  import { SKILL_ICONS, STAT_ICONS } from '../lib/magicIcons'
  import { attachNavigation } from '../lib/navigation'

  let {
    snapshot,
    book,
    bridge,
    ontab,
  }: { snapshot: Snapshot; book: Spellbook | null; bridge: Bridge; ontab: (tab: MainTab) => void } = $props()

  const CANVAS_WIDTH = 2507
  const CANVAS_HEIGHT = 1511
  let viewport = $state({ width: window.innerWidth, height: window.innerHeight })
  const scale = $derived(Math.min(viewport.width / CANVAS_WIDTH, viewport.height / CANVAS_HEIGHT))
  const offsetX = $derived((viewport.width - CANVAS_WIDTH * scale) / 2)
  const offsetY = $derived((viewport.height - CANVAS_HEIGHT * scale) / 2)

  $effect(() => {
    void snapshot
    bridge.send({ type: 'listMagic' })
  })

  // Design geometry (Magic / Iter 1).
  const TIER_X = 189.33
  const TIER_STEP = 296
  const CARD_W = 258.67
  const CARD_H = 69.33
  const ROW_STEP = 85.33
  const ROW_TOP = 21.33

  let category = $state<MagicCategory>('destruction')
  const school = $derived(category === 'powers' || category === 'shouts' ? null : schoolOf(category as School))
  const colour = $derived(school?.colour ?? (category === 'powers' ? '#d8c38e' : '#e9dfc2'))
  const skill = $derived(school && book ? book.skills[school.id] : 0)

  const spells = $derived((book?.spells ?? []).filter((s) => s.school === category))
  const knownCount = $derived(spells.filter((s) => s.known).length)
  const counts = $derived(
    Object.fromEntries(
      CATEGORIES.map((c) => [
        c.id,
        c.id === 'powers'
          ? (book?.powers.length ?? 0)
          : c.id === 'shouts'
            ? (book?.shouts.length ?? 0)
            : (book?.spells ?? []).filter((s) => s.school === c.id && s.known).length,
      ]),
    ) as Record<MagicCategory, number>,
  )

  // Lanes: the school's lines that have spells, each with its spells per tier
  // (known first), and its top and height in the tree.
  type Lane = { id: string; label: string; note: string; tiers: Spell[][]; top: number; height: number }
  const lanes = $derived.by((): Lane[] => {
    if (!school) return []
    const known = new Set(LINES[school.id].map((l) => l.id))
    const lines = [...LINES[school.id]]
    for (const s of spells) {
      if (!known.has(s.line)) {
        known.add(s.line)
        lines.push({ id: s.line, label: s.line, note: '' })
      }
    }
    let top = 0
    const out: Lane[] = []
    for (const line of lines) {
      const mine = spells.filter((s) => s.line === line.id)
      if (!mine.length) continue
      const tiers = TIERS.map((_, t) =>
        mine
          .filter((s) => s.tier === t)
          .sort((a, b) => a.order - b.order || a.name.localeCompare(b.name)),
      )
      const rows = Math.max(1, ...tiers.map((t) => t.length))
      const height = ROW_TOP * 2 + CARD_H + (rows - 1) * ROW_STEP
      out.push({ ...line, tiers, top, height })
      top += height
    }
    return out
  })
  const treeHeight = $derived(lanes.reduce((h, l) => h + l.height, 0))
  const currentTier = $derived(Math.min(4, Math.floor(skill / 25)))

  // Lines between cards: each card from the first card of the tier before,
  // straight on the first row, an elbow down to the others.
  type Segment = { x1: number; y1: number; x2: number; y2: number; dashed: boolean; known: boolean }
  const links = $derived.by(() => {
    const segments: Segment[] = []
    const joints: { x: number; y: number; known: boolean }[] = []
    for (const lane of lanes) {
      lane.tiers.forEach((cards, t) => {
        const parent = t > 0 ? lane.tiers[t - 1][0] : null
        if (!parent) return
        const x1 = TIER_X + (t - 1) * TIER_STEP + CARD_W
        const x2 = TIER_X + t * TIER_STEP
        const yParent = lane.top + ROW_TOP + CARD_H / 2
        cards.forEach((card, row) => {
          const y = yParent + row * ROW_STEP
          if (row === 0) {
            segments.push({ x1, y1: y, x2, y2: y, dashed: false, known: card.known })
          } else {
            const xm = x1 + 18.67
            segments.push({ x1, y1: yParent, x2: xm, y2: yParent, dashed: true, known: card.known })
            segments.push({ x1: xm, y1: yParent, x2: xm, y2: y, dashed: true, known: card.known })
            segments.push({ x1: xm, y1: y, x2, y2: y, dashed: true, known: card.known })
          }
          joints.push({ x: x2, y, known: card.known })
        })
      })
    }
    return { segments, joints }
  })

  // Selection: the focused card's id; the panel shows it.
  let selectedId = $state<string | null>(null)
  const grid = $derived<(Spell | Power | Shout)[]>(
    category === 'powers' ? (book?.powers ?? []) : category === 'shouts' ? (book?.shouts ?? []) : [],
  )
  const selectedSpell = $derived(spells.find((s) => s.id === selectedId) ?? null)
  const selectedOther = $derived(grid.find((g) => g.id === selectedId) ?? null)
  const fallback = $derived(spells.find((s) => s.hand) ?? spells.find((s) => s.known) ?? spells[0] ?? grid[0] ?? null)
  const shown = $derived(selectedSpell ?? selectedOther ?? fallback)
  const isSpell = (x: unknown): x is Spell => !!x && typeof x === 'object' && 'school' in x
  const isShout = (x: unknown): x is Shout => !!x && typeof x === 'object' && 'words' in x

  const spellLine = $derived(
    isSpell(shown)
      ? spells.filter((s) => s.line === shown.line).sort((a, b) => a.tier - b.tier || a.name.localeCompare(b.name))
      : [],
  )

  function stepCategory(step: -1 | 1) {
    const index = CATEGORIES.findIndex((c) => c.id === category)
    category = CATEGORIES[(index + step + CATEGORIES.length) % CATEGORIES.length].id
    selectedId = null
    setTimeout(() => canvas?.querySelector<HTMLElement>('.card')?.focus(), 0)
  }

  function equip(where: 'left' | 'right' | 'voice', target = shown): boolean {
    if (!target) return false
    if (isSpell(target)) {
      if (!target.known) return false
      bridge.send({ type: 'equipMagic', formId: target.id, where: target.twoHanded ? 'right' : where })
    } else {
      bridge.send({ type: 'equipMagic', formId: target.id, where: 'voice' })
    }
    return true
  }

  function favourite(): boolean {
    if (!shown || (isSpell(shown) && !shown.known)) return false
    bridge.send({ type: 'favoriteMagic', formId: shown.id })
    return true
  }

  let canvas = $state<HTMLElement>()
  $effect(() => {
    if (!canvas) return
    return attachNavigation(canvas, {
      initial: ['.card.selected', '.card'],
      onShoulder: (step) => ontab(nextTab('Magic', step)),
      hotkeys: {
        q: () => ontab(nextTab('Magic', -1)),
        e: () => ontab(nextTab('Magic', 1)),
        a: () => stepCategory(-1),
        d: () => stepCategory(1),
        // Space and clicks are "activate": the left hand. Enter: the right.
        enter: () => equip(category === 'powers' || category === 'shouts' ? 'voice' : 'right'),
        f: () => favourite(),
      },
    })
  })
  let placed = false
  $effect(() => {
    if (placed || !canvas || !book) return
    placed = true
    setTimeout(() => canvas?.querySelector<HTMLElement>('.card.selected, .card')?.focus(), 0)
  })

  function select(id: string, event: FocusEvent) {
    selectedId = id
    ;(event.currentTarget as HTMLElement).scrollIntoView?.({ block: 'nearest' })
  }

  const handLabel = (hand: Spell['hand']) => (hand === 'both' ? 'Both' : hand === 'left' ? 'Left' : hand === 'right' ? 'Right' : '')
  const gridPos = (index: number) => ({ left: TIER_X + (index % 5) * TIER_STEP, top: ROW_TOP + Math.floor(index / 5) * ROW_STEP })
  const tierName = (spell: Spell) => TIERS[spell.tier].label
</script>

<svelte:window onresize={() => (viewport = { width: window.innerWidth, height: window.innerHeight })} />

<div class="viewport">
  <div
    class="canvas"
    bind:this={canvas}
    style="transform: translate({offsetX}px, {offsetY}px) scale({scale}); width: {CANVAS_WIDTH}px; height: {CANVAS_HEIGHT}px;"
  >
    <TopBar
      player={snapshot.player}
      levelUp={snapshot.levelUp}
      active="Magic"
      {ontab}
      statusLine={school
        ? [
            { text: `${school.label} ${skill}`, tone: 'primary' },
            { text: `${knownCount} of ${spells.length} known` },
          ]
        : [{ text: `${grid.length} known`, tone: 'primary' }]}
    >
      {#snippet submenu()}
        <Hotkey key="A" />
        {#each CATEGORIES as c}
          <SubmenuItem
            label={c.label}
            count={counts[c.id]}
            active={c.id === category}
            onclick={() => {
              category = c.id
              selectedId = null
            }}
          >
            {#snippet icon(colour)}<Glyph path={c.icon} size={20} color={colour} />{/snippet}
          </SubmenuItem>
        {/each}
        <Hotkey key="D" />
      {/snippet}
    </TopBar>

    <main>
      <section class="spells">
        <div class="school-title">
          <p class="school-name" style="color: {colour}">{school?.label ?? (category === 'powers' ? 'Powers' : 'Shouts')}</p>
          <p class="school-info">
            {#if school}
              Skill {skill}  ·  {knownCount} of {spells.length} spells known
            {:else}
              {grid.length} known
            {/if}
          </p>
        </div>

        {#if school}
          {#each TIERS as tier, t}
            <div class="tier" style="left: {TIER_X + t * TIER_STEP}px">
              <p class="tier-name">{tier.label}</p>
              <p class="tier-requires">{tier.requires}</p>
            </div>
          {/each}
          <div class="track"></div>
          <div class="track-fill" style="width: {Math.min(1, skill / 100) * 1442.67}px; background: {colour}"></div>
        {/if}

        <div class="tree-scroll" class:grid-only={!school}>
          <div class="tree" style="height: {school ? treeHeight : Math.ceil(grid.length / 5) * ROW_STEP + ROW_TOP}px">
            {#if school}
              {#each TIERS as _, t}
                <div
                  class="band"
                  class:current={t === currentTier}
                  class:locked={t > currentTier}
                  style="left: {170.67 + t * TIER_STEP}px; height: {treeHeight}px"
                ></div>
              {/each}
              {#each lanes as lane, index}
                {#if index > 0}<div class="lane-rule" style="top: {lane.top}px"></div>{/if}
                <div class="lane" style="top: {lane.top + 24}px">
                  <p class="lane-name">{lane.label}</p>
                  {#if lane.note}<p class="lane-note">{lane.note}</p>{/if}
                </div>
              {/each}

              <svg class="links" width="1653" height={treeHeight} aria-hidden="true">
                {#each links.segments as s}
                  <line
                    x1={s.x1}
                    y1={s.y1}
                    x2={s.x2}
                    y2={s.y2}
                    stroke={alpha(colour, s.known ? 0.75 : 0.35)}
                    stroke-width="2.67"
                    stroke-dasharray={s.dashed ? '4.67 4.67' : 'none'}
                  />
                {/each}
              </svg>
              {#each links.joints as j}
                <span class="joint" style="left: {j.x - 4.67}px; top: {j.y - 4.67}px; background: {alpha(colour, j.known ? 0.75 : 0.35)}"></span>
              {/each}

              {#each lanes as lane}
                {#each lane.tiers as cards, t}
                  {#each cards as spell, row (spell.id)}
                    {@render card(spell, spellIcon(spell), spell.known, TIER_X + t * TIER_STEP, lane.top + ROW_TOP + row * ROW_STEP)}
                  {/each}
                {/each}
              {/each}
            {:else}
              {#each grid as item, index (item.id)}
                {@const pos = gridPos(index)}
                {@render card(item, category === 'powers' ? powerIcon(item.name) : shoutIcon(item.name), true, pos.left, pos.top)}
              {/each}
            {/if}
          </div>
        </div>
      </section>

      <aside class="detail">
        {#if shown}
          <div class="body">
            <div class="heading">
              <p class="detail-name">{shown.name}</p>
              <p class="detail-kind" style="color: {colour}">
                {#if isSpell(shown)}
                  {schoolOf(shown.school).label} · {tierName(shown)} · {shown.cast}
                {:else if isShout(shown)}
                  Shout
                {:else}
                  {(shown as Power).lesser ? 'Lesser power' : 'Power · once a day'}
                {/if}
              </p>
            </div>
            <div class="preview">
              <span class="halo" style="background: radial-gradient(ellipse at center, {alpha(colour, 0.32)} 0%, {alpha(colour, 0)} 70%)"></span>
              <Glyph
                path={isSpell(shown) ? spellIcon(shown) : isShout(shown) ? shoutIcon(shown.name) : powerIcon(shown.name)}
                size={164}
                color={isSpell(shown) && !shown.known ? '#5e7b8e' : colour}
              />
            </div>
            {#if isSpell(shown)}
              <div class="stats">
                <div class="stat">
                  <p class="stat-label"><Glyph path={STAT_ICONS.Magicka} size={19} color="#a9c3d1" />Magicka</p>
                  <p class="stat-value">{shown.cost}</p>
                </div>
                <div class="stat">
                  <p class="stat-label">
                    <Glyph path={SKILL_ICONS[schoolOf(shown.school).label]} size={19} color={colour} />Requires
                  </p>
                  <p class="stat-value">{shown.minimumSkill > 0 ? `Skill ${shown.minimumSkill}` : 'Any skill'}</p>
                </div>
                <div class="stat">
                  <p class="stat-label"><Glyph path={STAT_ICONS.Value} size={19} color="#f2c66a" />Tome</p>
                  <p class="stat-value">{shown.tome !== null ? `${shown.tome} g` : '—'}</p>
                </div>
              </div>
            {/if}
            {#if shown.description}<p class="description">{shown.description}</p>{/if}
            {#if isSpell(shown) && spellLine.length > 1}
              <p class="label">Spell line</p>
              <div class="chips">
                {#each spellLine as s, i}
                  {#if i > 0}<span class="chevron">›</span>{/if}
                  <span
                    class="chip"
                    class:current={s.id === shown.id}
                    style={s.id === shown.id ? `background: ${alpha(colour, 0.18)}; border-color: ${colour}` : ''}
                  >
                    {s.name}
                  </span>
                {/each}
              </div>
            {/if}
            {#if isShout(shown)}
              <p class="label">Words of power</p>
              <div class="words">
                {#each shown.words as w}
                  <div class="word" class:known={w.known} class:unlocked={w.unlocked}>
                    <p class="word-dragon">{w.word}</p>
                    <p class="word-translation">{w.known ? w.translation : '—'}</p>
                  </div>
                {/each}
              </div>
              <p class="cooldown">Cooldown {shown.words.map((w) => Math.round(w.cooldown)).join(' / ')} s</p>
            {/if}
          </div>
          <div class="actions">
            {#if isSpell(shown) && !shown.known}
              <p class="learn">Learn it from a spell tome{shown.tome !== null ? ` (${shown.tome} g)` : ''}.</p>
            {:else if isSpell(shown)}
              {#if shown.twoHanded}
                <button class="key-button primary" onclick={() => equip('right')}><span class="key">Enter</span>Both hands</button>
              {:else}
                <button class="key-button primary" onclick={() => equip('left')}><span class="key">LMB</span>Left</button>
                <button class="key-button primary" onclick={() => equip('right')}><span class="key">RMB</span>Right</button>
              {/if}
              <button class="key-button" onclick={favourite}><span class="key">F</span>{shown.favorite ? 'Unfavorite' : 'Favorite'}</button>
            {:else}
              <button class="key-button primary" onclick={() => equip('voice')}><span class="key">Enter</span>Equip</button>
              <button class="key-button" onclick={favourite}><span class="key">F</span>{shown.favorite ? 'Unfavorite' : 'Favorite'}</button>
            {/if}
          </div>
        {/if}
      </aside>
    </main>

    <footer>
      {#if school}
        <Hotkey key="Space" action="Left hand" />
        <Hotkey key="Enter" action="Right hand" />
      {:else}
        <Hotkey key="Enter" action="Equip" />
      {/if}
      <Hotkey key="F" action="Favourite" />
      <Hotkey key={snapshot.toggleKey ?? 'F4'} action="Close" />
    </footer>
  </div>
</div>

{#snippet card(item: Spell | Power | Shout, icon: string, known: boolean, left: number, top: number)}
  {@const hand = isSpell(item) ? item.hand : (item as Power).equipped ? 'right' : null}
  <button
    class="card"
    class:known
    class:selected={item.id === shown?.id}
    style="left: {left}px; top: {top}px; {known ? `border-color: ${alpha(colour, 0.5)}` : ''}"
    onfocus={(event) => select(item.id, event)}
    onmouseenter={(event) => event.currentTarget.focus()}
    onclick={() => equip(isSpell(item) ? 'left' : 'voice', item)}
    oncontextmenu={(event) => {
      event.preventDefault()
      equip(isSpell(item) ? 'right' : 'voice', item)
    }}
  >
    <span class="slot" style="border-color: {known ? alpha(colour, 0.6) : 'rgba(94, 123, 142, 0.6)'}">
      <span class="ring" style="border-color: {known ? alpha(colour, 0.22) : 'rgba(94, 123, 142, 0.22)'}"></span>
      <span class="icon"><Glyph path={icon} size={32} color={known ? colour : '#5e7b8e'} /></span>
    </span>
    <span class="card-name">{item.name}</span>
    {#if hand}
      <span class="hand">{isSpell(item) ? handLabel(item.hand) : 'Voice'}</span>
    {/if}
    {#if item.favorite}<span class="favorite"></span>{/if}
  </button>
{/snippet}

<style>
  .viewport {
    position: fixed;
    top: 0;
    left: 0;
    width: 100%;
    height: 100%;
    overflow: hidden;
    background: #070b10;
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
    position: relative;
    flex: 1 1 0;
    min-height: 0;
    margin-top: 32px;
  }
  .spells {
    position: absolute;
    top: 0;
    left: 0;
    width: 1653.33px;
    height: 100%;
  }
  .school-title {
    position: absolute;
    top: 0;
    left: 0;
    display: flex;
    align-items: flex-end;
    white-space: nowrap;
  }
  .school-name {
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 37px;
    line-height: 1;
    letter-spacing: 2.96px;
    text-transform: uppercase;
  }
  .school-info {
    margin-left: 24px;
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 21px;
    line-height: 1.25;
    white-space: pre;
    color: #a9c3d1;
  }
  .tier {
    position: absolute;
    top: 72px;
    white-space: nowrap;
  }
  .tier-name {
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 20px;
    line-height: 1.1;
    letter-spacing: 2px;
    text-transform: uppercase;
    color: var(--ink);
  }
  .tier-requires {
    margin-top: 4px;
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 19px;
    line-height: 1;
    color: #a9c3d1;
  }
  .track,
  .track-fill {
    position: absolute;
    top: 144px;
    left: 189.33px;
    height: 2.67px;
  }
  .track {
    width: 1442.67px;
    background: #2f4e62;
  }

  .tree-scroll {
    position: absolute;
    top: 184px;
    left: 0;
    right: 0;
    bottom: 0;
    overflow-x: hidden;
    overflow-y: auto;
  }
  .tree-scroll.grid-only {
    top: 72px;
  }
  .tree-scroll::-webkit-scrollbar {
    width: 0;
  }
  .tree {
    position: relative;
    width: 1653.33px;
  }
  .band {
    position: absolute;
    top: 0;
    width: 296px;
    border: 1.33px solid rgba(47, 78, 98, 0.35);
  }
  .band.current {
    background: rgba(168, 230, 255, 0.03);
  }
  .band.locked {
    background: rgba(3, 7, 11, 0.34);
  }
  .lane-rule {
    position: absolute;
    left: 0;
    width: 1653.33px;
    height: 1.33px;
    background: #1e3444;
  }
  .lane {
    position: absolute;
    left: 0;
    width: 149.33px;
  }
  .lane-name {
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 19px;
    line-height: 1.15;
    letter-spacing: 1.52px;
    text-transform: uppercase;
    white-space: nowrap;
    color: var(--ink);
  }
  .lane-note {
    margin-top: 5.33px;
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 19px;
    line-height: 1;
    color: #a9c3d1;
  }
  .links {
    position: absolute;
    top: 0;
    left: 0;
    pointer-events: none;
  }
  .joint {
    position: absolute;
    width: 9.33px;
    height: 9.33px;
    -webkit-transform: rotate(45deg);
    transform: rotate(45deg);
    pointer-events: none;
  }

  .card {
    position: absolute;
    display: flex;
    align-items: center;
    width: 258.67px;
    height: 69.33px;
    /* The design's 13.33 right padding cut "Chain Lightning" short here. */
    padding: 0 4px 0 9.33px;
    background: rgba(10, 22, 32, 0.82);
    border: 1.33px dashed #4a6a80;
    border-radius: 2.67px;
    text-align: left;
  }
  .card.known {
    border-style: solid;
    box-shadow: 0 7.1px 12.4px rgba(3, 7, 11, 0.4);
  }
  .card.selected,
  .card:focus {
    border-style: solid;
    border-color: var(--accent) !important;
    box-shadow:
      0 0 19.56px rgba(168, 230, 255, 0.25),
      0 0 0 1px rgba(168, 230, 255, 0.4);
  }
  .slot {
    position: relative;
    flex-shrink: 0;
    width: 48px;
    height: 48px;
    background: rgba(10, 22, 32, 0.72);
    border: 1.33px solid;
    border-radius: 2.67px;
  }
  .ring {
    position: absolute;
    top: 4px;
    left: 4px;
    width: 34.67px;
    height: 34.67px;
    border: 1.33px solid;
  }
  .icon {
    position: absolute;
    top: 5.33px;
    left: 5.33px;
  }
  .card-name {
    min-width: 0;
    margin-left: 13.33px;
    overflow: hidden;
    font-family: var(--font-number);
    font-weight: 400;
    font-size: 26.67px;
    line-height: 1.1;
    white-space: nowrap;
    text-overflow: ellipsis;
    color: #a9c3d1;
  }
  .card.known .card-name {
    color: var(--ink);
  }
  .hand {
    position: absolute;
    top: -13.33px;
    right: 9px;
    display: flex;
    align-items: center;
    height: 21.33px;
    padding: 0 8px;
    background: #0e1a26;
    border: 1.33px solid var(--accent);
    font-family: var(--font-number);
    font-variant: small-caps;
    font-weight: 500;
    font-size: 21.33px;
    line-height: 1;
    letter-spacing: 0.85px;
    color: var(--accent);
  }
  .favorite {
    position: absolute;
    top: -10px;
    left: 2px;
    width: 9.33px;
    height: 9.33px;
    background: #f2c66a;
    box-shadow: 0 0 8px rgba(242, 198, 106, 0.6);
    -webkit-transform: rotate(45deg);
    transform: rotate(45deg);
  }

  .detail {
    position: absolute;
    top: 0;
    left: 1696px;
    display: flex;
    flex-direction: column;
    width: 693.33px;
    height: 100%;
    /* v3 panel */
    background: rgba(10, 22, 32, 0.6);
    border: 1px solid var(--border-subtle);
    border-radius: 12px;
    overflow: hidden;
  }
  .body {
    display: flex;
    flex-direction: column;
    flex: 1 1 0;
    min-height: 0;
    padding: 32px 37.33px;
    overflow: hidden;
  }
  .body > * + * {
    margin-top: 21.33px;
  }
  .detail-name {
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 35px;
    line-height: 1.15;
    letter-spacing: 1.4px;
    color: var(--ink);
  }
  .detail-kind {
    margin-top: 21px;
    font-family: var(--font-condensed-medium);
    font-weight: 500;
    font-size: 21px;
    line-height: normal;
    letter-spacing: 0.84px;
  }
  .preview {
    position: relative;
    display: flex;
    align-items: center;
    justify-content: center;
    flex-shrink: 0;
    width: 618.67px;
    height: 339.67px;
    background: rgba(7, 11, 16, 0.45);
  }
  .halo {
    position: absolute;
    top: 36.67px;
    left: 136px;
    width: 346.67px;
    height: 266.67px;
  }
  .preview > :global(svg) {
    position: relative;
  }
  .stats {
    display: flex;
  }
  .stat + .stat {
    margin-left: 13.33px;
  }
  .stat {
    display: flex;
    flex-direction: column;
    width: 197.33px;
    height: 80px;
    padding: 13.33px 16px;
    background: rgba(7, 11, 16, 0.5);
    border: 1.33px solid #1e3444;
    border-radius: 8px;
  }
  .stat-label {
    display: flex;
    align-items: center;
    font-family: var(--font-condensed-medium);
    font-weight: 500;
    font-size: 19px;
    line-height: normal;
    letter-spacing: 0.76px;
    color: #a9c3d1;
  }
  .stat-label > :global(svg) {
    margin-right: 8px;
  }
  .stat-value {
    margin-top: 5.33px;
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 27px;
    line-height: 1;
    letter-spacing: 0.54px;
    white-space: nowrap;
    color: var(--ink);
  }
  .description {
    font-family: var(--font-read);
    font-weight: 400;
    font-size: 24px;
    line-height: 1.4;
    color: var(--text-secondary);
  }
  .label {
    font-family: var(--font-condensed-medium);
    font-weight: 500;
    font-size: 19px;
    line-height: normal;
    letter-spacing: 0.76px;
    text-transform: uppercase;
    color: #a9c3d1;
  }
  .chips {
    display: flex;
    flex-wrap: wrap;
    align-items: center;
  }
  .chip {
    margin: 0 8px 8px 0;
    padding: 4px 10.67px;
    background: rgba(7, 11, 16, 0.5);
    border: 1.33px solid #2f4e62;
    border-radius: 2px;
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 17px;
    line-height: 1;
    white-space: nowrap;
    color: #c9dce6;
  }
  .chip.current {
    color: var(--ink);
  }
  .chevron {
    margin: 0 8px 8px 0;
    font-family: var(--font-medium);
    font-size: 21px;
    color: var(--muted);
  }
  .words {
    display: flex;
  }
  .word + .word {
    margin-left: 13.33px;
  }
  .word {
    width: 180px;
    padding: 12px 16px;
    background: rgba(7, 11, 16, 0.5);
    border: 1.33px dashed #4a6a80;
  }
  .word.known {
    border-style: solid;
    border-color: rgba(233, 223, 194, 0.5);
  }
  .word.unlocked {
    border-color: #e9dfc2;
    background: rgba(233, 223, 194, 0.12);
  }
  .word-dragon {
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 27px;
    letter-spacing: 2px;
    text-transform: uppercase;
    color: var(--ink);
  }
  .word-translation {
    margin-top: 4px;
    font-family: var(--font-condensed-medium);
    font-weight: 500;
    font-size: 19px;
    color: #a9c3d1;
  }
  .cooldown {
    font-family: var(--font-medium);
    font-size: 19px;
    color: #a9c3d1;
  }
  .actions {
    display: flex;
    flex-shrink: 0;
    padding: 18.67px 37.33px 24px;
    border-top: 1px solid var(--border-subtle);
  }
  .key-button + .key-button {
    margin-left: 10.67px;
  }
  .key-button {
    display: flex;
    align-items: center;
    height: 48px;
    padding: 0 21.33px;
    background: rgba(7, 11, 16, 0.5);
    border: 1.33px solid #2f4e62;
    border-radius: 2.67px;
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 22.67px;
    line-height: normal;
    letter-spacing: 2.27px;
    text-transform: uppercase;
    white-space: nowrap;
    color: var(--ink);
  }
  .key {
    display: flex;
    align-items: center;
    height: 26.67px;
    margin-right: 10.67px;
    padding: 0 8px;
    border: 1.33px solid #4a6a80;
    font-family: var(--font-number);
    font-weight: 400;
    font-size: 21.33px;
    letter-spacing: 0;
    text-transform: none;
    color: #a9c3d1;
  }
  .key-button.primary {
    background: rgba(168, 230, 255, 0.14);
    border-color: var(--accent);
  }
  .key-button.primary .key {
    border-color: var(--accent);
    color: var(--accent);
  }
  .key-button:focus {
    border-color: var(--negative);
  }
  .learn {
    font-family: var(--font-medium);
    font-style: italic;
    font-size: 21px;
    color: #a9c3d1;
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
