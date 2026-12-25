// Change a line here and you fly somewhere else. The pictures are in the same order in pictures.ts.
export interface Destination {
  place: string
  minutes: number
  breakMinutes: number
}

export const DESTINATIONS: Destination[] = [
  { place: 'Venus', minutes: 10, breakMinutes: 5 },
  { place: 'Mars', minutes: 15, breakMinutes: 5 },
  { place: 'Ceres', minutes: 25, breakMinutes: 5 },
  { place: 'Jupiter', minutes: 45, breakMinutes: 10 },
]

export const FIRST_CHOICE = 1
