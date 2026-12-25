// Where kobo.css puts the red button, in CSS pixels.
const LEFT = 548
const TOP = 500
const WIDTH = 220
const HEIGHT = 78

export function isOnButton(x: number, y: number): boolean {
  const isAcross = x >= LEFT && x < LEFT + WIDTH
  const isDown = y >= TOP && y < TOP + HEIGHT

  return isAcross && isDown
}
