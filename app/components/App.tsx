import { Component } from '@geastack/core'
import { voyage } from '../stores/Voyage'
import { Back } from './Back'
import { Flight } from './Flight'
import { Landed } from './Landed'
import { Port } from './Port'

export class App extends Component {
  template() {
    return (
      <div class="screen">
        {voyage.scene === 'port' && <Port />}
        {voyage.scene === 'flight' && <Flight />}
        {voyage.scene === 'landed' && <Landed />}
        {voyage.scene === 'back' && <Back />}
      </div>
    )
  }
}
