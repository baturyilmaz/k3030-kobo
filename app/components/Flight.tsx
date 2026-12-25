import { Component } from '@geastack/core'
import shootingStar from '../assets/shooting-star.png'
import sky from '../assets/sky.png'
import starPassed from '../assets/star-passed.png'
import star from '../assets/star.png'
import { goals, ships, steam } from '../lib/pictures'
import { CHEERS, NO_STAR, starNumber } from '../lib/timetable'
import { voyage } from '../stores/Voyage'
import { Hint } from './Hint'

const STARS = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9]
const STEP_WIDTH = 43
const DRIFTS = 3

function isPassed(place: number): boolean {
  return place < voyage.step
}

// The star that is passed has a wider picture.
function starRowLeft(place: number): number {
  const start = isPassed(place) ? 205 : 208

  return start + place * STEP_WIDTH
}

// A shooting star falls where the ship is not: ahead of it at first, behind it and above the steam later.
function isStarAhead(): boolean {
  return voyage.step < 5
}

function starLeft(): number {
  const start = isStarAhead() ? 590 : 270

  return start - voyage.starPlace * 70
}

function starTop(): number {
  const height = starNumber(voyage.beat) % 3
  const start = isStarAhead() ? 160 + height * 25 : 145

  return start + voyage.starPlace * 28
}

export class Flight extends Component {
  template() {
    return (
      <div class="scene">
        <img class="sky" src={sky} />
        <span class="title">{CHEERS[voyage.step]}</span>
        <img class={`goal goal-${voyage.choice}`} src={goals[voyage.choice]} />
        {STARS.map(place => (
          <img class={isPassed(place) ? 'star star-passed' : 'star'} src={isPassed(place) ? starPassed : star} style={{ left: `${starRowLeft(place)}px` }} />
        ))}
        {voyage.starPlace !== NO_STAR && <img class="shooting-star" src={shootingStar} style={{ left: `${starLeft()}px`, top: `${starTop()}px` }} />}
        <img class="ship" src={ships[voyage.step]} style={{ left: `${voyage.step * STEP_WIDTH - 62}px` }} />
        <img class="steam" src={steam[voyage.step][voyage.beat % DRIFTS]} style={{ left: `${voyage.step * STEP_WIDTH - 92}px` }} />
        <span class="minutes-left">{voyage.minutes}</span>
        <span class="under-way">{`min to ${voyage.destination.place}`}</span>
        <Hint first={voyage.isHeld ? 'keep holding' : 'hold the red button'} second={voyage.isHeld ? 'to turn back ...' : 'to turn back'} />
      </div>
    )
  }
}
