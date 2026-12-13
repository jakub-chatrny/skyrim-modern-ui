<script lang="ts">
  // Figma "v3/Submenu Item": icon, label and count, underlined when active.
  // The sub-menu row under the main tabs (outfits, item categories, quest
  // filters, schools) is built from these on every tab.
  import type { Snippet } from 'svelte'

  let {
    label,
    count,
    active = false,
    onclick,
    icon,
    editing = false,
    placeholder = '',
  }: {
    label: string
    count?: number | string
    active?: boolean
    onclick?: () => void
    /** Drawn 22 px; the colour to use is passed in. */
    icon?: Snippet<[string]>
    /** Being renamed: a caret after the label, the placeholder while it is empty. */
    editing?: boolean
    placeholder?: string
  } = $props()
</script>

<button class="item" class:active {onclick}>
  {#if icon}<span class="icon">{@render icon(active ? '#e4f3fa' : '#8fa9b8')}</span>{/if}
  {#if editing}
    <span class="label editing" class:empty={!label}>{label || placeholder}</span><span class="caret"></span>
  {:else}
    <span class="label">{label}</span>
  {/if}
  {#if count !== undefined}<span class="count">{count}</span>{/if}
</button>

<style>
  .item {
    display: flex;
    align-items: center;
    height: 40px;
    border-bottom: 2px solid transparent;
  }
  .item > * + * {
    margin-left: 10px;
  }
  .icon {
    display: flex;
    align-items: center;
    justify-content: center;
    width: 22px;
    height: 22px;
  }
  .label {
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 23px;
    line-height: normal;
    white-space: nowrap;
    color: var(--text-dim);
  }
  /* Renaming: a still caret (no blinking: the page must not change every frame). */
  .label.editing {
    color: var(--text-primary);
  }
  .label.empty {
    color: var(--text-faint);
  }
  .item > .caret {
    width: 2px;
    height: 26px;
    margin-left: 2px;
    background: var(--gold);
  }
  .count {
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 20px;
    line-height: normal;
    color: var(--text-faint);
  }
  .active {
    border-bottom-color: var(--text-primary);
  }
  .active .label {
    color: var(--text-primary);
  }
  .active .count {
    color: var(--text-muted);
  }
  .item:focus {
    border-bottom-color: var(--negative);
  }
</style>
