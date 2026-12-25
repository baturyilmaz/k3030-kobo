import { Display, Store } from '@geastack/core'
import { DESTINATIONS, FIRST_CHOICE } from '../lib/destinations'
import type { Destination } from '../lib/destinations'
import { addStamp, GOAL, isNewDay, reachesGoal, readRow, writeRow } from '../lib/logbook'
import { beatAt, beatsIn, breakLeft, flightMs, minutesLeft, NO_STAR, starPlaceAt, stepAt, STEPS } from '../lib/timetable'

export type Scene = 'port' | 'flight' | 'landed' | 'back'

const HOLD_MS = 2_000
const HOLD_HINT_MS = 300
// How long a new screen has to stand before a press counts.
const CALM_MS = 1_000
const DEMO_LANDED_MS = 12_000

class Voyage extends Store {
  scene: Scene = 'port'
  choice = FIRST_CHOICE
  step = 0
  beat = 0
  starPlace = NO_STAR
  breakLeft = 0
  flights = 0
  flownMinutes = 0
  row: number[] = []
  lastFlightMs = 0
  demo = false
  isHeld = false

  now = 0
  sceneSince = 0
  heldSince = 0
  pressWaits = false

  get destination(): Destination {
    return DESTINATIONS[this.choice]
  }

  private get beats(): number {
    return beatsIn(this.destination.minutes, this.demo)
  }

  get minutes(): number {
    return minutesLeft(this.beat, this.beats, this.destination.minutes)
  }

  // What the screen says after a landing.
  get welcome(): string {
    if (this.breakLeft === 0) return 'Ready to fly!'

    return this.isAtGoal() ? `${GOAL} minutes!` : `Welcome to ${this.destination.place}!`
  }

  get praise(): string {
    return this.isAtGoal() ? 'You made the whole voyage. What a pilot!' : `${this.destination.minutes} minutes well flown.`
  }

  get progress(): string {
    if (this.isAtGoal()) return ''

    return this.flownMinutes < GOAL ? `${this.flownMinutes} of ${GOAL} min` : `${this.flownMinutes} min`
  }

  private isAtGoal(): boolean {
    return reachesGoal(this.flownMinutes, this.destination.minutes)
  }

  start(): void {
    this.readLogbook()
  }

  // Runs about twenty times a second.
  tick(now: number): void {
    this.now = now

    if (this.pressWaits && this.isCalm()) this.launch()

    if (this.scene === 'flight') this.fly()

    if (this.isOnBreak()) this.countBreak()

    if (this.demo && this.scene === 'landed' && now - this.sceneSince > DEMO_LANDED_MS) this.show('port')
  }

  turnMoon(clicks: number): void {
    if (this.scene === 'flight') return

    if (this.scene !== 'port') {
      this.show('port')

      return
    }

    this.choice = Math.min(DESTINATIONS.length - 1, Math.max(0, this.choice + clicks))
    localStorage.setItem('choice', String(this.choice))
  }

  // Demo flights are only in memory, so the logbook is read again.
  switchDemo(): void {
    if (this.scene !== 'port') return

    this.demo = !this.demo
    this.readLogbook()
  }

  press(): void {
    if (this.scene === 'flight') {
      this.heldSince = this.now

      return
    }

    // People press twice when a slow panel starts to flash. Only the port remembers a press.
    if (this.isCalm() || this.scene === 'port') this.pressWaits = true
  }

  release(): void {
    this.heldSince = 0
    this.isHeld = false
  }

  private isCalm(): boolean {
    return this.now - this.sceneSince >= CALM_MS
  }

  private launch(): void {
    this.pressWaits = false
    this.release()
    this.step = 0
    this.beat = 0
    this.starPlace = NO_STAR
    this.show('flight')
  }

  private fly(): void {
    const heldMs = this.heldSince > 0 ? this.now - this.heldSince : 0

    if (heldMs >= HOLD_MS) {
      this.release()
      this.show('back')

      return
    }

    if (heldMs >= HOLD_HINT_MS && !this.isHeld) this.isHeld = true

    const length = flightMs(this.destination.minutes, this.demo)
    const flownMs = this.now - this.sceneSince
    const step = stepAt(flownMs, length)

    if (step === STEPS) {
      this.land()

      return
    }

    const beat = beatAt(flownMs, length, this.beats)
    const starPlace = starPlaceAt(flownMs, length, this.beats)

    if (step !== this.step) this.step = step
    if (beat !== this.beat) this.beat = beat
    if (starPlace !== this.starPlace) this.starPlace = starPlace
  }

  private isOnBreak(): boolean {
    return this.scene === 'landed' && this.breakLeft > 0
  }

  // Nobody watches the screen in a break, so its end comes with a flash.
  private countBreak(): void {
    const left = breakLeft(this.now - this.sceneSince, this.destination.breakMinutes, this.demo)

    if (left === this.breakLeft) return

    this.breakLeft = left

    if (left === 0) Display.epaperFullRefresh()
  }

  private land(): void {
    this.release()
    this.flights = this.flights + 1
    this.flownMinutes = this.flownMinutes + this.destination.minutes
    this.startRowOnNewDay()
    this.row = addStamp(this.row, this.choice)
    this.lastFlightMs = Date.now()
    this.breakLeft = this.destination.breakMinutes
    this.show('landed')

    if (!this.demo) this.writeLogbook()
  }

  private show(scene: Scene): void {
    Display.epaperFullRefresh()
    this.scene = scene
    this.sceneSince = this.now
  }

  private startRowOnNewDay(): void {
    if (isNewDay(Date.now(), this.lastFlightMs)) this.row = []
  }

  // GeaStack answers with an empty text, not with null, when nothing was stored yet.
  private readLogbook(): void {
    this.choice = Number(localStorage.getItem('choice') || String(FIRST_CHOICE))
    this.flights = Number(localStorage.getItem('flights') || '0')
    this.flownMinutes = Number(localStorage.getItem('flown minutes') || '0')
    this.row = readRow(localStorage.getItem('row') || '')
    this.lastFlightMs = Number(localStorage.getItem('last flight') || '0')
    this.startRowOnNewDay()
  }

  private writeLogbook(): void {
    localStorage.setItem('flights', String(this.flights))
    localStorage.setItem('flown minutes', String(this.flownMinutes))
    localStorage.setItem('row', writeRow(this.row))
    localStorage.setItem('last flight', String(this.lastFlightMs))
  }
}

export const voyage = new Voyage()
