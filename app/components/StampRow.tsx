import { Component } from '@geastack/core'
import { voyage } from '../stores/Voyage'
import { Stamps } from './Stamps'

// Before the first stamp the row says what it is for.
export class StampRow extends Component {
  template() {
    return (
      <div class="stamp-row">
        {voyage.row.length === 0 && <span class="stamp-note">your stamps land here</span>}
        {voyage.row.length > 0 && <Stamps />}
      </div>
    )
  }
}
