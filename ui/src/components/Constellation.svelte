<script lang="ts">
  // A skill's perk tree as a constellation (Skills / Iter 1): perks are stars
  // at the game's own perk-grid positions, fitted into the box, with links
  // between them. Taken perks glow in the skill tree's colour, perks that can
  // be taken now show a ring, the rest a faint dot.
  import type { Perk, SkillTree } from '../bridge/types'

  let {
    skill,
    colour,
    width,
    height,
    star = 46.93,
    labels = false,
    selectedId = null,
    interactive = false,
    onselect,
    onactivate,
  }: {
    skill: SkillTree
    colour: string
    width: number
    height: number
    star?: number
    labels?: boolean
    selectedId?: string | null
    interactive?: boolean
    onselect?: (perk: Perk) => void
    onactivate?: (perk: Perk) => void
  } = $props()

  // Margins keep the stars and their labels inside the box.
  const PAD_X = 90
  const PAD_TOP = 40
  const PAD_BOTTOM = 70

  const placed = $derived.by(() => {
    const perks = skill.perks
    if (!perks.length) return new Map<string, { x: number; y: number }>()
    const xs = perks.map((p) => p.x)
    const ys = perks.map((p) => p.y)
    const [minX, maxX, minY, maxY] = [Math.min(...xs), Math.max(...xs), Math.min(...ys), Math.max(...ys)]
    const pad = (labels ? 1 : 0.4)
    const scale = Math.min(
      (width - PAD_X * 2 * pad) / Math.max(1, maxX - minX),
      (height - (PAD_TOP + PAD_BOTTOM) * pad) / Math.max(1, maxY - minY),
    )
    const midX = (minX + maxX) / 2
    const midY = (minY + maxY) / 2
    const centreY = PAD_TOP * pad + (height - (PAD_TOP + PAD_BOTTOM) * pad) / 2
    return new Map(perks.map((p) => [p.id, { x: width / 2 + (p.x - midX) * scale, y: centreY - (p.y - midY) * scale }]))
  })

  const state = (p: Perk) => (p.rank > 0 ? 'taken' : p.available ? 'available' : 'locked')
  const rgba = (a: number) => {
    const n = parseInt(colour.slice(1), 16)
    return `rgba(${(n >> 16) & 255}, ${(n >> 8) & 255}, ${n & 255}, ${a})`
  }

  const links = $derived(
    skill.perks.flatMap((from) =>
      from.links
        .map((id) => skill.perks.find((p) => p.id === id))
        .filter((to): to is Perk => !!to)
        .map((to) => ({ a: placed.get(from.id)!, b: placed.get(to.id)!, from, to })),
    ),
  )
  const scaleStar = $derived(star / 46.93)
</script>

<div class="constellation" style="width: {width}px; height: {height}px">
  <svg class="links" {width} {height} aria-hidden="true">
    {#each links as link}
      {#if link.from.rank > 0 && link.to.rank > 0}
        <line x1={link.a.x} y1={link.a.y} x2={link.b.x} y2={link.b.y} stroke={rgba(0.8)} stroke-width={2.13 * scaleStar} stroke-linecap="round" />
      {:else if link.from.rank > 0}
        <line x1={link.a.x} y1={link.a.y} x2={link.b.x} y2={link.b.y} stroke={rgba(0.45)} stroke-width={1.33 * scaleStar} stroke-linecap="round" />
      {:else}
        <line
          x1={link.a.x}
          y1={link.a.y}
          x2={link.b.x}
          y2={link.b.y}
          stroke="rgba(143, 169, 184, 0.22)"
          stroke-width={1.6 * scaleStar}
          stroke-linecap="round"
          stroke-dasharray="{4 * scaleStar} {5.4 * scaleStar}"
        />
      {/if}
    {/each}
  </svg>

  {#each skill.perks as perk (perk.id)}
    {@const at = placed.get(perk.id)!}
    {@const kind = state(perk)}
    {@const selected = perk.id === selectedId}
    <button
      class="star {kind}"
      class:selected
      data-perk-id={perk.id}
      tabindex={interactive ? 0 : -1}
      disabled={!interactive}
      style="left: {at.x - star / 2}px; top: {at.y - star / 2}px; width: {star}px; height: {star}px"
      onfocus={() => onselect?.(perk)}
      onmouseenter={(event) => interactive && event.currentTarget.focus()}
      onclick={() => onactivate?.(perk)}
      aria-label={perk.name}
    >
      {#if kind !== 'locked' || selected}
        <span
          class="glow"
          style="background: radial-gradient(circle, {rgba(kind === 'taken' ? 0.45 : selected ? 0.4 : 0.25)} 0%, {rgba(0)} 60%)"
        ></span>
      {/if}
      <svg viewBox="0 0 46.93 46.93" width={star} height={star} aria-hidden="true">
        {#if kind === 'taken'}
          <path
            d="M23.47 12.17L25.73 21.21L34.77 23.47L25.73 25.73L23.47 34.77L21.21 25.73L12.17 23.47L21.21 21.21Z"
            fill={colour}
          />
          <circle cx="23.47" cy="23.47" r="2.61" fill="white" />
        {:else if kind === 'available' || selected}
          <circle cx="23.47" cy="23.47" r="8.67" stroke={rgba(0.9)} stroke-width="1.73" fill="none" />
          <circle cx="23.47" cy="23.47" r="2.93" fill={rgba(0.85)} />
        {:else}
          <circle cx="23.47" cy="23.47" r="3.67" fill="rgba(143, 169, 184, 0.45)" />
        {/if}
        {#if selected && kind === 'taken'}
          <circle cx="23.47" cy="23.47" r="15" stroke={rgba(0.9)} stroke-width="1.73" fill="none" />
        {/if}
      </svg>
    </button>
    {#if labels}
      <p class="label {kind}" style="left: {at.x}px; top: {at.y - star / 2 + 47.2}px">
        <span class="label-name">{perk.name}</span>
        <span class="label-rank" style={kind === 'taken' ? `color: ${colour}` : ''}>{perk.rank}/{perk.ranks}</span>
      </p>
    {/if}
  {/each}
</div>

<style>
  .constellation {
    position: relative;
  }
  .links {
    position: absolute;
    top: 0;
    left: 0;
    pointer-events: none;
  }
  .star {
    position: absolute;
    display: block;
    padding: 0;
    background: none;
    border: 0;
  }
  .star:disabled {
    cursor: default;
  }
  .star svg {
    position: relative;
    display: block;
    overflow: visible;
  }
  .glow {
    position: absolute;
    top: -35%;
    left: -35%;
    width: 170%;
    height: 170%;
  }
  .star:focus {
    outline: none;
  }
  .label {
    position: absolute;
    display: flex;
    align-items: center;
    margin: 0;
    padding: 2.67px 6.67px;
    background: rgba(5, 9, 13, 0.72);
    line-height: 1;
    white-space: nowrap;
    -webkit-transform: translateX(-50%);
    transform: translateX(-50%);
    pointer-events: none;
  }
  .label-name {
    font-family: var(--font-condensed-medium);
    font-weight: 500;
    font-size: 16px;
    letter-spacing: 0.64px;
    text-transform: uppercase;
    color: #8fa9b8;
  }
  .label-rank {
    margin-left: 8px;
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 17px;
    color: #8fa9b8;
  }
  .label.taken .label-name {
    color: var(--ink);
  }
  .label.available .label-name {
    color: #c9dce6;
  }
</style>
