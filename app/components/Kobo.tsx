import { Component } from '@geastack/core'
import band from '../assets/band.png'
import { App } from './App'
import { Moon } from './Moon'
import { RedButton } from './RedButton'

// The timer, and below it its two controls.
export class Kobo extends Component {
  template() {
    return (
      <div class="kobo">
        <App />
        <img class="band" src={band} />
        <Moon />
        <RedButton />
      </div>
    )
  }
}
