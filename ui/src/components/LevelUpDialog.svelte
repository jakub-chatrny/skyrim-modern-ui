<script lang="ts">
  // Figma "Level up / v3" (node 80:7334): over the dimmed Skills tab, the next
  // level and the three attributes to raise, each with its value before and
  // after. The screen passes its keys in (A / D or the arrows choose, Enter
  // raises), so this only draws and reports.
  import type { Attribute, LevelUpInfo } from '../bridge/types'
  import Hotkey from './Hotkey.svelte'

  let {
    info,
    selected,
    busy = false,
    onselect,
    onconfirm,
  }: {
    info: LevelUpInfo
    selected: Attribute
    busy?: boolean
    onselect: (attribute: Attribute) => void
    onconfirm: () => void
  } = $props()

  const ATTRIBUTES: { id: Attribute; label: string; colour: string }[] = [
    { id: 'health', label: 'Health', colour: 'var(--health)' },
    { id: 'magicka', label: 'Magicka', colour: 'var(--mana)' },
    { id: 'stamina', label: 'Stamina', colour: 'var(--stamina)' },
  ]
  const label = $derived(ATTRIBUTES.find((a) => a.id === selected)?.label ?? '')
  // The bar shows the value before as part of the value after plus some room.
  const BAR = 320
  const share = (value: number) => (BAR * value) / (value + info.gain * 4)
</script>

<div class="dim">
  <section class="dialog" aria-label="Level up">
    <p class="eyebrow">Level up</p>
    <p class="title">Level {info.nextLevel}</p>
    {#if info.supported}
      <p class="lead read">
        Choose an attribute to raise by {info.gain}. You also gain a perk point to spend in any skill.
      </p>

      <div class="cards">
        {#each ATTRIBUTES as attribute}
          {@const value = info[attribute.id]}
          {@const active = attribute.id === selected}
          <button
            class="card"
            class:active
            style={active ? `border-color: ${attribute.colour}` : ''}
            tabindex="-1"
            disabled={busy}
            onclick={() => (active ? onconfirm() : onselect(attribute.id))}
          >
            {#if active}<span class="tint" style="background: {attribute.colour}"></span>{/if}
            <span class="name" style={active ? `color: ${attribute.colour}` : ''}>{attribute.label}</span>
            <span class="values">
              <span class="before">{value}</span>
              <span class="arrow">→</span>
              <span class="after">{value + info.gain}</span>
            </span>
            <span class="bar">
              <span class="have" style="width: {share(value)}px; background: {attribute.colour}"></span>
              <span class="gain" style="width: {share(info.gain)}px; background: {attribute.colour}"></span>
            </span>
            <span class="note">
              +{info.gain} {attribute.id}{#if attribute.id === 'stamina'}<span class="sep">·</span>+{info.carryGain} carry weight{/if}
            </span>
          </button>
        {/each}
      </div>

      <footer>
        <Hotkey key="A D" action="Choose" />
        <button class="key-button" tabindex="-1" disabled={busy} onclick={onconfirm}>
          <Hotkey key="Enter" action={busy ? 'Raising…' : `Raise ${label}`} />
        </button>
        <Hotkey key="Q E" action="Later" />
      </footer>
    {:else}
      <p class="lead read">This game version levels up only in the game's own skills menu.</p>
      <footer>
        <Hotkey key="Q E" action="Later" />
      </footer>
    {/if}
  </section>
</div>

<style>
  /* Everything under the header rows, dimmed. */
  .dim {
    position: absolute;
    z-index: 5;
    top: 151px;
    left: -40px;
    right: -40px;
    bottom: -32px;
    display: flex;
    align-items: center;
    justify-content: center;
    background: rgba(7, 11, 16, 0.82);
  }
  .dialog {
    display: flex;
    flex-direction: column;
    align-items: center;
    padding: 56px 64px 48px;
    background: rgba(10, 22, 32, 0.96);
    border: 1px solid var(--border-default);
    border-radius: 16px;
    box-shadow: 0 24px 80px rgba(0, 0, 0, 0.55);
  }
  p {
    margin: 0;
  }
  .eyebrow {
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 22px;
    letter-spacing: 4px;
    text-transform: uppercase;
    color: var(--gold);
  }
  .title {
    margin-top: 8px;
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 80px;
    line-height: 1.1;
    color: var(--text-primary);
  }
  .lead {
    width: 1000px;
    margin-top: 12px;
    text-align: center;
    font-size: 26px;
  }
  .cards {
    display: flex;
    margin-top: 48px;
  }
  .card + .card {
    margin-left: 32px;
  }
  .card {
    position: relative;
    display: flex;
    flex-direction: column;
    align-items: flex-start;
    width: 384px;
    height: 296px;
    padding: 32px;
    overflow: hidden;
    text-align: left;
    background: rgba(10, 22, 32, 0.6);
    border: 1px solid var(--border-default);
    border-radius: 12px;
    cursor: pointer;
  }
  .card.active {
    padding: 31px;
    border-width: 2px;
  }
  .card:disabled {
    cursor: default;
  }
  /* The chosen card's colour, faintly, behind its content. */
  .tint {
    position: absolute;
    top: 0;
    left: 0;
    width: 100%;
    height: 100%;
    opacity: 0.08;
  }
  .name,
  .values,
  .bar,
  .note {
    position: relative;
  }
  .name {
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 30px;
    letter-spacing: 1.2px;
    text-transform: uppercase;
    line-height: normal;
    color: var(--text-muted);
  }
  .values {
    display: flex;
    align-items: center;
    margin-top: 28px;
    font-family: var(--font-display);
    font-weight: 700;
    font-size: 56px;
    line-height: 1.1;
  }
  .before {
    color: var(--text-faint);
  }
  .arrow {
    margin: 0 16px;
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 36px;
    color: var(--text-faint);
  }
  .after {
    color: var(--text-secondary);
  }
  .card.active .after {
    color: var(--text-primary);
  }
  .bar {
    display: flex;
    width: 320px;
    height: 6px;
    margin-top: 24px;
    overflow: hidden;
    border-radius: 3px;
    background: var(--bg-glow);
  }
  .have {
    height: 6px;
    opacity: 0.45;
  }
  .gain {
    height: 6px;
  }
  .note {
    margin-top: 20px;
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 22px;
    line-height: normal;
    white-space: nowrap;
    color: var(--text-muted);
  }
  .sep {
    margin: 0 10px;
  }
  footer {
    display: flex;
    align-items: center;
    margin-top: 48px;
  }
  footer > :global(* + *) {
    margin-left: 28px;
  }
  .key-button {
    padding: 0;
    background: none;
    border: 0;
    cursor: pointer;
  }
</style>
