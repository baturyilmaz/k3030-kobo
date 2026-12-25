import { Component } from '@geastack/core'
import port from '../assets/port.png'
import { dials, worlds } from '../lib/pictures'
import { voyage } from '../stores/Voyage'
import { Hint } from './Hint'
import { StampRow } from './StampRow'

export class Port extends Component {
  template() {
    return (
      <div class="scene">
        <img class="port" src={port} />
        <img class="world" src={worlds[voyage.choice]} />
        <span class="title">Where to?</span>
        <span class="corner">{voyage.demo ? 'Demo' : `Flight ${voyage.flights + 1}`}</span>
        <div class="choice">
          <span class="choice-minutes">{voyage.destination.minutes}</span>
          <span class="choice-unit">min</span>
        </div>
        <span class="destination">{`to ${voyage.destination.place}`}</span>
        <img class={`dial dial-${voyage.choice}`} src={dials[voyage.choice]} />
        <StampRow />
        <Hint first="press the red button" second="to launch" />
      </div>
    )
  }
}
