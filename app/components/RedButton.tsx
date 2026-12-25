import { Component } from '@geastack/core'
import button from '../assets/button.png'
import { isOnButton } from '../lib/redButton'
import { voyage } from '../stores/Voyage'

// The button also hears of a finger that has slid off it.
function follow(x: number, y: number): void {
  if (!isOnButton(x, y)) voyage.release()
}

export class RedButton extends Component {
  template() {
    return (
      <div
        class="red-button"
        onPointerDown={() => voyage.press()}
        onPointerMove={event => follow(event.clientX, event.clientY)}
        onPointerUp={() => voyage.release()}
        onPointerCancel={() => voyage.release()}
      >
        <img src={button} />
      </div>
    )
  }
}
