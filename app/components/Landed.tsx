import { Component } from '@geastack/core'
import { arrivals, landings } from '../lib/pictures'
import { voyage } from '../stores/Voyage'
import { Hint } from './Hint'
import { StampRow } from './StampRow'

export class Landed extends Component {
  template() {
    return (
      <div class="scene">
        <img class="landed" src={landings[voyage.choice]} />
        <span class="title">{voyage.welcome}</span>
        <span class="note">{voyage.praise}</span>
        <span class="corner">{voyage.progress}</span>
        <img class="arrival" src={arrivals[voyage.choice]} />
        <StampRow />
        <Hint
          first={voyage.breakLeft > 0 ? `take a break: ${voyage.breakLeft} min` : 'press the red button'}
          second={voyage.breakLeft > 0 ? 'or press to fly again' : 'to fly again'}
        />
      </div>
    )
  }
}
