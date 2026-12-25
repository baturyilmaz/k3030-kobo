// The ship moves in ten steps. The first picture and the landing are full refreshes of the
// panel, the nine steps between them are quick partial ones.
export const STEPS = 10

// What the title says at each step.
export const CHEERS = [
  'Lift-off!',
  'Off we go!',
  'Full speed ahead!',
  'Nice and steady!',
  'Keep going!',
  'Halfway there!',
  'Past halfway!',
  'Still on course!',
  'Not far now!',
  'Almost there!',
]

// Between two steps the flight has beats: the steam drifts and the minutes count down.
const BEATS_IN_MINUTE = 2
const DEMO_BEATS = 20

// Every few beats a shooting star falls through the sky, in a few quick places.
const STAR_BEATS = 6
const STAR_PLACES = 3
const STAR_PLACE_MS = 800
export const NO_STAR = -1

const DEMO_MS = 25_000
const DEMO_BREAK_MS = 8_000

export function flightMs(minutes: number, demo: boolean): number {
  return demo ? DEMO_MS : minutes * 60_000
}

export function stepAt(flownMs: number, flightLengthMs: number): number {
  const step = Math.floor((flownMs * STEPS) / flightLengthMs)

  return Math.min(STEPS, Math.max(0, step))
}

export function beatsIn(minutes: number, demo: boolean): number {
  return demo ? DEMO_BEATS : minutes * BEATS_IN_MINUTE
}

export function beatAt(flownMs: number, flightLengthMs: number, beats: number): number {
  return Math.floor((flownMs * beats) / flightLengthMs)
}

export function minutesLeft(beat: number, beats: number, minutes: number): number {
  return Math.ceil((minutes * (beats - beat)) / beats)
}

// Which shooting star of the flight is next, or falls now.
export function starNumber(beat: number): number {
  return Math.floor(beat / STAR_BEATS)
}

export function starPlaceAt(flownMs: number, flightLengthMs: number, beats: number): number {
  const every = (flightLengthMs * STAR_BEATS) / beats
  if (flownMs < every) return NO_STAR

  const place = Math.floor((flownMs % every) / STAR_PLACE_MS)

  return place < STAR_PLACES ? place : NO_STAR
}

export function breakLeft(restedMs: number, minutes: number, demo: boolean): number {
  const length = demo ? DEMO_BREAK_MS : minutes * 60_000

  return Math.max(0, Math.ceil(minutes - (minutes * restedMs) / length))
}
