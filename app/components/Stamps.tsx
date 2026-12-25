import { Component } from '@geastack/core'
import { emptyPlace, stamps } from '../lib/pictures'
import { voyage } from '../stores/Voyage'

const PLACES = [0, 1, 2, 3, 4, 5]

function pictureAt(place: number): string {
  if (place >= voyage.row.length) return emptyPlace

  return stamps[voyage.row[place]][place]
}

export class Stamps extends Component {
  template() {
    return (
      <div class="stamps">
        {PLACES.map(place => (
          <img class="stamp" src={pictureAt(place)} style={{ left: `${place * 69}px` }} />
        ))}
      </div>
    )
  }
}
