import { Component } from '@geastack/core'
import { moonTouch } from '../lib/moon'
import { moons } from '../lib/pictures'
import { voyage } from '../stores/Voyage'

function touch(x: number, y: number): void {
  const now = performance.now()
  moonTouch.down(x, y, now)
}

function drag(x: number, y: number): void {
  const clicks = moonTouch.move(x, y)
  if (clicks !== 0) voyage.turnMoon(clicks)
}

function lift(): void {
  const clicks = moonTouch.up()
  if (clicks !== 0) voyage.turnMoon(clicks)
}

export class Moon extends Component {
  template() {
    return (
      <div
        class="moon"
        onPointerDown={event => touch(event.clientX, event.clientY)}
        onPointerMove={event => drag(event.clientX, event.clientY)}
        onPointerUp={() => lift()}
        onPointerCancel={() => moonTouch.cancel()}
      >
        <img src={moons[voyage.choice]} />
      </div>
    )
  }
}
