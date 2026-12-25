// The row of stamps at the bottom of the screen.
export const PLACES = 6

// Minutes of the whole voyage, over all flights.
export const GOAL = 3030

const KEPT = 3
const NIGHT_MS = 5 * 3_600_000

// A full row makes room by keeping only its last stamps.
export function addStamp(row: number[], choice: number): number[] {
  const kept = row.length < PLACES ? row : row.slice(PLACES - KEPT)

  return [...kept, choice]
}

// A new row starts after a night's rest. The clock may also have lost its time while switched off.
export function isNewDay(nowMs: number, lastFlightMs: number): boolean {
  return nowMs < lastFlightMs || nowMs - lastFlightMs > NIGHT_MS
}

export function writeRow(row: number[]): string {
  return row.join(',')
}

export function readRow(text: string): number[] {
  if (text === '') return []

  return text.split(',').map(choice => Number(choice))
}

// True only for the flight that crosses the line.
export function reachesGoal(flownMinutes: number, flightMinutes: number): boolean {
  return flownMinutes >= GOAL && flownMinutes - flightMinutes < GOAL
}
