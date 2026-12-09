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
  }: {
    label: string
    count?: number | string
    active?: boolean
    onclick?: () => void
    /** Drawn 22 px; the colour to use is passed in. */
    icon?: Snippet<[string]>
  } = $props()
</script>

<button class="item" class:active {onclick}>
  {#if icon}<span class="icon">{@render icon(active ? '#e4f3fa' : '#8fa9b8')}</span>{/if}
  <span class="label">{label}</span>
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
