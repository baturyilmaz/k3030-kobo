import { Component } from '@geastack/core'
import back from '../assets/back.png'
import { Hint } from './Hint'

export class Back extends Component {
  template() {
    return (
      <div class="scene">
        <img class="back" src={back} />
        <span class="title">Back on Earth.</span>
        <span class="note">The stars will wait. No stamp this time.</span>
        <Hint first="press the red button" second="to try again" />
      </div>
    )
  }
}
