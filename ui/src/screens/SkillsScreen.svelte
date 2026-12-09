<script lang="ts">
  // Figma node 38:5629 "Skills / Iter 1" (file Skyrim-Modern-UI), at the
  // design's pixel sizes on the shared 2507 x 1511 canvas. The selected
  // skill's perk tree as a constellation in the middle, the skills either side
  // dimmed, the skill's level and progress under it, and all eighteen skills
  // in a ribbon at the bottom, grouped by the three guardian trees.
  import sky from '../assets/design/skills/sky.svg'
  import type { Attribute, Bridge, Perk, SkillTree, SkillTrees, Snapshot } from '../bridge/types'
  import Constellation from '../components/Constellation.svelte'
  import Hotkey from '../components/Hotkey.svelte'
  import LevelUpDialog from '../components/LevelUpDialog.svelte'
  import TopBar, { type MainTab, nextTab } from '../components/TopBar.svelte'
  import { attachNavigation } from '../lib/navigation'

  let {
    snapshot,
    trees,
    bridge,
    ontab,
  }: { snapshot: Snapshot; trees: SkillTrees | null; bridge: Bridge; ontab: (tab: MainTab) => void } = $props()

  const CANVAS_WIDTH = 2507
  const CANVAS_HEIGHT = 1511
  let viewport = $state({ width: window.innerWidth, height: window.innerHeight })
  const scale = $derived(Math.min(viewport.width / CANVAS_WIDTH, viewport.height / CANVAS_HEIGHT))
  const offsetX = $derived((viewport.width - CANVAS_WIDTH * scale) / 2)
  const offsetY = $derived((viewport.height - CANVAS_HEIGHT * scale) / 2)

  $effect(() => {
    void snapshot
    bridge.send({ type: 'listSkills' })
  })

  const TREES = [
    { id: 'warrior', label: 'The Warrior', colour: '#efa07e', skills: ['OneHanded', 'TwoHanded', 'Archery', 'Block', 'HeavyArmor', 'Smithing'] },
    { id: 'mage', label: 'The Mage', colour: '#93b6ff', skills: ['Alteration', 'Conjuration', 'Destruction', 'Enchanting', 'Illusion', 'Restoration'] },
    { id: 'thief', label: 'The Thief', colour: '#8fd3b0', skills: ['Alchemy', 'LightArmor', 'Lockpicking', 'Pickpocket', 'Sneak', 'Speech'] },
  ] as const
  const colourOf = (skill: SkillTree) => TREES.find((t) => t.id === skill.tree)?.colour ?? '#a8e6ff'

  // The ribbon's order, which A / D and the arrows step through.
  const ordered = $derived(
    TREES.flatMap((t) => t.skills.map((id) => trees?.skills.find((s) => s.id === id)).filter((s): s is SkillTree => !!s)),
  )
  let index = $state(0)
  const current = $derived(ordered[index] ?? null)
  const previous = $derived(ordered.length ? ordered[(index - 1 + ordered.length) % ordered.length] : null)
  const following = $derived(ordered.length ? ordered[(index + 1) % ordered.length] : null)

  function stepSkill(step: -1 | 1) {
    if (!ordered.length) return
    index = (index + step + ordered.length) % ordered.length
    selectedId = null
    setTimeout(focusFirstStar, 0)
  }
  function pickSkill(i: number) {
    index = i
    selectedId = null
    setTimeout(focusFirstStar, 0)
  }

  // Selected perk: the focused star; else the first that can be taken.
  let selectedId = $state<string | null>(null)
  const selected = $derived(
    current?.perks.find((p) => p.id === selectedId) ?? current?.perks.find((p) => p.available) ?? current?.perks[0] ?? null,
  )

  function unlock(perk: Perk | null = selected): boolean {
    if (!perk || !perk.available) return false
    bridge.send({ type: 'unlockPerk', formId: perk.id })
    setTimeout(() => bridge.send({ type: 'listSkills' }), 150)
    return true
  }

  // A waiting level-up comes first, as in the game's skills menu: the dialog
  // takes A / D, the arrows and Enter until it is answered (Q / E leave it).
  const ATTRIBUTE_ORDER: Attribute[] = ['health', 'magicka', 'stamina']
  const levelUp = $derived(snapshot.levelUp)
  const levelDialog = $derived(!!levelUp?.pending)
  let attribute = $state<Attribute>('health')
  let raising = $state(false)
  $effect(() => {
    void snapshot
    raising = false
  })
  function chooseAttribute(step: -1 | 1) {
    const at = ATTRIBUTE_ORDER.indexOf(attribute)
    attribute = ATTRIBUTE_ORDER[(at + step + ATTRIBUTE_ORDER.length) % ATTRIBUTE_ORDER.length]
  }
  function raise() {
    if (raising || !levelUp?.pending || !levelUp.supported) return
    raising = true
    bridge.send({ type: 'levelUp', attribute })
  }

  let canvas = $state<HTMLElement>()
  // For a quoted attribute selector (CSS.escape may be missing in Ultralight).
  const quote = (value: string) => value.replace(/["\\]/g, '\\$&')
  function focusFirstStar() {
    const id = selected?.id
    const star =
      (id && canvas?.querySelector<HTMLElement>(`.centre .star[data-perk-id="${quote(id)}"]`)) ||
      canvas?.querySelector<HTMLElement>('.centre .star')
    star?.focus()
  }
  $effect(() => {
    if (!canvas) return
    return attachNavigation(canvas, {
      initial: ['.centre .star'],
      onShoulder: (step) => ontab(nextTab('Skills', step)),
      hotkeys: {
        q: () => ontab(nextTab('Skills', -1)),
        e: () => ontab(nextTab('Skills', 1)),
        a: () => (levelDialog ? chooseAttribute(-1) : stepSkill(-1)),
        d: () => (levelDialog ? chooseAttribute(1) : stepSkill(1)),
        arrowleft: () => (levelDialog ? (chooseAttribute(-1), true) : false),
        arrowright: () => (levelDialog ? (chooseAttribute(1), true) : false),
        // The stars behind the dialog keep still while it is open.
        arrowup: () => levelDialog,
        arrowdown: () => levelDialog,
        w: () => levelDialog,
        s: () => levelDialog,
        enter: () => (levelDialog ? raise() : unlock()),
      },
    })
  })
  let placed = false
  $effect(() => {
    if (placed || !canvas || !current) return
    placed = true
    setTimeout(focusFirstStar, 0)
  })

  // Where the selected star is, for the perk card beside it.
  const CENTRE = { left: 693.33, top: 0, width: 933.33, height: 906.67 }
  let starAt = $state<{ x: number; y: number } | null>(null)
  $effect(() => {
    void selected
    void current
    setTimeout(() => {
      const box = canvas?.querySelector<HTMLElement>('.centre')
      const star = selected && box?.querySelector<HTMLElement>(`.star[data-perk-id="${quote(selected.id)}"]`)
      starAt = star ? { x: star.offsetLeft + star.offsetWidth / 2, y: star.offsetTop + star.offsetHeight / 2 } : null
    }, 0)
  })
  const CARD_W = 440
  // Left of the star when there is room, else right; kept inside the area.
  const card = $derived.by(() => {
    if (!starAt) return null
    const sx = CENTRE.left + starAt.x
    const sy = CENTRE.top + starAt.y
    const left = sx - 56 - CARD_W > 0 ? sx - 56 - CARD_W : sx + 56
    // Above the star's label: the card ends 60 px above the star.
    const top = Math.max(0, Math.min(sy - 260, 987 - 300))
    return { left, top, sx, sy, fromX: left < sx ? left + CARD_W : left, fromY: top + 146 }
  })

  const percent = (p: number | undefined) => Math.round((p ?? 0) * 100)
  const levelColour = (s: SkillTree) => (s.level >= 100 ? '#f2b65a' : '#c9dce6')
</script>

<svelte:window onresize={() => (viewport = { width: window.innerWidth, height: window.innerHeight })} />

<div class="viewport">
  <div
    class="canvas"
    bind:this={canvas}
    style="transform: translate({offsetX}px, {offsetY}px) scale({scale}); width: {CANVAS_WIDTH}px; height: {CANVAS_HEIGHT}px;"
  >
    <img class="sky" alt="" src={sky} />

    <TopBar player={snapshot.player} levelUp={snapshot.levelUp} active="Skills" {ontab}>
      {#snippet status()}
        {#if trees}
          <p class="points">{trees.perkPoints} perk{trees.perkPoints === 1 ? '' : 's'} to spend</p>
        {/if}
      {/snippet}
    </TopBar>

    <main>
      {#if !trees}
        <p class="empty">Reading the skills…</p>
      {:else if current}
        <div class="stage">
          {#if previous}
            <button class="neighbour" style="left: 0" onclick={() => stepSkill(-1)} tabindex="-1">
              <Constellation skill={previous} colour={colourOf(previous)} width={400} height={360} star={29.87} />
              <p class="neighbour-name">{previous.name}<span>{previous.level}</span></p>
            </button>
            <button class="arrow" style="left: 453.33px" onclick={() => stepSkill(-1)} tabindex="-1">‹</button>
          {/if}
          {#if following}
            <button class="neighbour" style="left: 1920px" onclick={() => stepSkill(1)} tabindex="-1">
              <Constellation skill={following} colour={colourOf(following)} width={400} height={360} star={29.87} />
              <p class="neighbour-name">{following.name}<span>{following.level}</span></p>
            </button>
            <button class="arrow" style="left: 1845.33px" onclick={() => stepSkill(1)} tabindex="-1">›</button>
          {/if}

          <div class="centre" style="left: {CENTRE.left}px; top: {CENTRE.top}px">
            {#key current.id}
              <Constellation
                skill={current}
                colour={colourOf(current)}
                width={CENTRE.width}
                height={CENTRE.height - 60}
                labels
                interactive
                selectedId={selected?.id ?? null}
                onselect={(perk) => (selectedId = perk.id)}
                onactivate={(perk) => unlock(perk)}
              />
            {/key}
          </div>

          <div class="title">
            <p class="title-row">{current.name}<span style="color: {colourOf(current)}">{current.level}</span></p>
            <div class="progress">
              <span class="bar"><span class="fill" style="width: {percent(current.progress) * 4}px; background: {colourOf(current)}"></span></span>
              <p class="progress-text">{percent(current.progress)}% to {current.level + 1}  ·  {current.ranksTaken} of {current.ranksTotal} ranks</p>
            </div>
          </div>

          {#if selected && card}
            <svg class="card-link" width="2320" height="987" aria-hidden="true">
              <line x1={card.fromX} y1={card.fromY} x2={card.sx} y2={card.sy} stroke="rgba(168, 230, 255, 0.5)" stroke-width="1.33" stroke-linecap="round" />
            </svg>
            <div class="perk-card" style="left: {card.left}px; top: {card.top}px">
              <p class="perk-name">{selected.name}</p>
              <p class="perk-rank">
                Rank {selected.rank} / {selected.ranks}{selected.rank < selected.ranks && selected.requires > 0 ? `  ·  Needs ${selected.requires}` : ''}
              </p>
              <p class="perk-description">{selected.description}</p>
              {#if selected.available}
                <button class="key-button primary" onclick={() => unlock()}><span class="key">Enter</span>Unlock</button>
              {:else if selected.rank >= selected.ranks}
                <p class="perk-note">Every rank taken.</p>
              {:else if trees.perkPoints === 0}
                <p class="perk-note">No perk points to spend.</p>
              {:else if current.level < selected.requires}
                <p class="perk-note">Needs {current.name} {selected.requires}.</p>
              {:else}
                <p class="perk-note">Take the perk before it first.</p>
              {/if}
            </div>
          {/if}
        </div>

        <div class="ribbon">
          {#each TREES as tree}
            <div class="tree">
              <p class="sign" style="color: {tree.colour}">
                <svg width="13.33" height="13.33" viewBox="0 0 13.33 13.33" aria-hidden="true">
                  <path d="M6.67 0L8 5.33L13.33 6.67L8 8L6.67 13.33L5.33 8L0 6.67L5.33 5.33Z" fill={tree.colour} />
                </svg>
                {tree.label}
              </p>
              <div class="skills">
                {#each tree.skills as skillId}
                  {@const s = ordered.find((x) => x.id === skillId)}
                  {#if s}
                    <button
                      class="skill"
                      class:active={s.id === current.id}
                      tabindex="-1"
                      onclick={() => pickSkill(ordered.indexOf(s))}
                    >
                      <span class="skill-name">{s.name}</span>
                      <span class="skill-level" style="color: {s.id === current.id ? tree.colour : levelColour(s)}">{s.level}</span>
                    </button>
                  {/if}
                {/each}
              </div>
            </div>
          {/each}
        </div>
      {/if}
    </main>

    {#if levelUp?.pending}
      <LevelUpDialog info={levelUp} selected={attribute} busy={raising} onselect={(a) => (attribute = a)} onconfirm={raise} />
    {/if}

    <footer>
      <Hotkey key="A D" action="Skill" />
      {#if selected?.available}<Hotkey key="Enter" action="Unlock" />{/if}
      <Hotkey key={snapshot.toggleKey ?? 'F4'} action="Close" />
    </footer>
  </div>
</div>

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
  /* The design's "Sky": 2560 x 1440 at the frame's corner, its drawing reaching
     past it (inset -8.33% -15.1% 0 -14.06%). Under everything. */
  .sky {
    position: absolute;
    z-index: -1;
    top: -120px;
    left: -386.56px;
    width: 3306.67px;
    height: 1560px;
    pointer-events: none;
  }
  p {
    margin: 0;
  }
  .points {
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 24px;
    line-height: 1.25;
    white-space: nowrap;
    color: #f2b65a;
  }
  .empty {
    font-family: var(--font-medium);
    font-style: italic;
    font-size: 22px;
    color: var(--muted);
  }

  main {
    display: flex;
    flex-direction: column;
    align-items: center;
    flex: 1 1 0;
    min-height: 0;
    margin-top: 32px;
  }
  .stage {
    position: relative;
    flex-shrink: 0;
    width: 2320px;
    height: 987.33px;
  }
  .neighbour {
    position: absolute;
    top: 242.67px;
    width: 400px;
    height: 440px;
    padding: 0;
    opacity: 0.62;
    background: none;
    border: 0;
  }
  .neighbour-name {
    position: absolute;
    top: 381.33px;
    left: 0;
    width: 100%;
    text-align: center;
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 20px;
    line-height: 1.1;
    letter-spacing: 2px;
    text-transform: uppercase;
    white-space: nowrap;
    color: var(--ink);
  }
  .neighbour-name span {
    margin-left: 8px;
    font-size: 27px;
    letter-spacing: 0.54px;
    color: #a9c3d1;
  }
  .arrow {
    position: absolute;
    top: 402.67px;
    padding: 0;
    background: none;
    border: 0;
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 74.67px;
    line-height: 1;
    color: #a9c3d1;
  }
  .centre {
    position: absolute;
    width: 933.33px;
    height: 906.67px;
  }
  .title {
    position: absolute;
    top: 896px;
    left: 0;
    width: 100%;
    display: flex;
    flex-direction: column;
    align-items: center;
  }
  .title-row {
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 58.67px;
    line-height: 1;
    letter-spacing: 4.69px;
    text-transform: uppercase;
    white-space: nowrap;
    color: var(--ink);
  }
  .title-row span {
    margin-left: 24px;
  }
  .progress {
    display: flex;
    align-items: center;
    margin-top: 13.33px;
  }
  .bar {
    position: relative;
    display: block;
    width: 400px;
    height: 5.33px;
    background: rgba(7, 11, 16, 0.6);
    border: 1.33px solid rgba(143, 169, 184, 0.35);
  }
  .fill {
    position: absolute;
    top: -1.33px;
    left: -1.33px;
    height: 5.33px;
  }
  .progress-text {
    margin-left: 16px;
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 19px;
    line-height: 1;
    white-space: pre;
    color: #a9c3d1;
  }
  .card-link {
    position: absolute;
    top: 0;
    left: 0;
    pointer-events: none;
  }
  .perk-card {
    position: absolute;
    display: flex;
    flex-direction: column;
    width: 440px;
    padding: 26.67px;
    background: rgba(10, 22, 32, 0.86);
    border: 1px solid var(--border-default);
    border-radius: 12px;
    box-shadow: 0 10.67px 18.67px rgba(3, 7, 11, 0.6);
  }
  .perk-card > * + * {
    margin-top: 13.33px;
  }
  .perk-name {
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 24px;
    line-height: 1.15;
    letter-spacing: 0.96px;
    color: var(--ink);
  }
  .perk-rank {
    font-family: var(--font-condensed-medium);
    font-weight: 500;
    font-size: 19px;
    letter-spacing: 0.76px;
    white-space: pre;
    color: var(--accent);
  }
  .perk-description {
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 19px;
    line-height: 1.15;
    color: #c9dce6;
  }
  .perk-note {
    font-family: var(--font-medium);
    font-style: italic;
    font-size: 19px;
    color: #a9c3d1;
  }
  .key-button {
    display: flex;
    align-items: center;
    justify-content: center;
    width: 384px;
    height: 48px;
    background: rgba(168, 230, 255, 0.14);
    border: 1.33px solid var(--accent);
    border-radius: 2.67px;
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 22.67px;
    letter-spacing: 2.27px;
    text-transform: uppercase;
    color: var(--ink);
  }
  .key {
    display: flex;
    align-items: center;
    height: 26.67px;
    margin-right: 10.67px;
    padding: 0 8px;
    border: 1.33px solid var(--accent);
    font-family: var(--font-number);
    font-weight: 400;
    font-size: 21.33px;
    letter-spacing: 0;
    text-transform: none;
    color: var(--accent);
  }

  .ribbon {
    display: flex;
    align-items: flex-start;
    margin-top: 55px;
  }
  .tree + .tree {
    margin-left: 53.33px;
  }
  .sign {
    display: flex;
    align-items: center;
    font-family: var(--font-condensed-medium);
    font-weight: 500;
    font-size: 16px;
    line-height: 1;
    letter-spacing: 0.64px;
    text-transform: uppercase;
    white-space: nowrap;
  }
  .sign svg {
    margin-right: 9.33px;
  }
  .skills {
    display: flex;
    margin-top: 10.67px;
  }
  .skill + .skill {
    margin-left: 8px;
  }
  .skill {
    display: flex;
    flex-direction: column;
    align-items: center;
    width: 112px;
    padding: 10.67px 8px;
    background: none;
    border: 1.33px solid transparent;
    text-align: center;
  }
  .skill.active {
    background: rgba(28, 48, 66, 0.85);
    border-color: var(--accent);
  }
  .skill-name {
    display: flex;
    align-items: flex-end;
    justify-content: center;
    width: 96px;
    height: 34px;
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 17px;
    line-height: 1;
    color: #a9c3d1;
  }
  .skill.active .skill-name {
    color: var(--ink);
  }
  .skill-level {
    margin-top: 12px;
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 27px;
    line-height: 1;
    letter-spacing: 0.54px;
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
