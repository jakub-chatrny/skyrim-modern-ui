// Typing into the page. In game Prisma UI passes no typed characters to the
// page, so while a text field is open the plugin turns key presses into
// characters on the player's keyboard layout and calls window.smuiText. In a
// browser the real key events are used. Either way the screen's own keys
// (navigation.ts) are held off until the field closes.
import type { Bridge } from '../bridge/types'

/** What the plugin sends: a typed character, or a key by name. */
export type TextInput = { text: string } | { key: 'backspace' | 'enter' | 'escape' }

declare global {
  interface Window {
    smuiText?: (json: string) => void
  }
}

export function startTextEntry(bridge: Bridge, onInput: (input: TextInput) => void): () => void {
  window.smuiText = (json) => onInput(JSON.parse(json) as TextInput)

  // Browser: first in line, so navigation.ts never sees the keys.
  const onKeydown = (event: KeyboardEvent) => {
    event.preventDefault()
    event.stopImmediatePropagation()
    if (event.key === 'Backspace') onInput({ key: 'backspace' })
    else if (event.key === 'Enter') onInput({ key: 'enter' })
    else if (event.key === 'Escape') onInput({ key: 'escape' })
    else if (event.key.length === 1 && !event.ctrlKey && !event.metaKey) onInput({ text: event.key })
  }
  window.addEventListener('keydown', onKeydown, true)
  bridge.send({ type: 'textEntry', on: true })

  return () => {
    window.removeEventListener('keydown', onKeydown, true)
    delete window.smuiText
    bridge.send({ type: 'textEntry', on: false })
  }
}

/** Up to `max` characters (code points, so accented letters count once). */
export function limitText(text: string, max: number): string {
  return Array.from(text).slice(0, max).join('')
}
