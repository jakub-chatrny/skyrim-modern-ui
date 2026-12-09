<script lang="ts">
  // Figma "v3/Key": a key cap, optionally followed by what it does.
  let { key, action }: { key: string; action?: string } = $props()
</script>

<span class="hotkey">
  <span class="key">{key}</span>
  {#if action}<span class="action">{action}</span>{/if}
</span>

<style>
  .hotkey {
    display: flex;
    align-items: center;
    flex-shrink: 0;
    font-family: var(--font-medium);
    font-weight: 500;
    font-size: 20px;
    line-height: normal;
    white-space: nowrap;
  }
  .key {
    display: flex;
    align-items: center;
    justify-content: center;
    padding: 3px 11px;
    color: var(--text-secondary);
    background: var(--bg-panel);
    border: 1px solid var(--border-default);
    border-radius: 4px;
  }
  .action {
    margin-left: 10px;
    color: var(--text-dim);
  }
</style>
