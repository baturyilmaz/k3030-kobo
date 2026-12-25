// Turns a finger on the moon into clicks. Distances are in CSS pixels.
const CENTRE = 418
const CLICK_WIDTH = 60
const STILL_WIDTH = 12
const HOLD_MS = 2_000

export class MoonTouch {
  // A finger that has not moved yet may still become a tap or a hold.
  private isStill = false
  private downAt = 0
  private downX = 0
  private downY = 0
  private clickX = 0

  down(x: number, y: number, now: number): void {
    this.isStill = true
    this.downAt = now
    this.downX = x
    this.downY = y
    this.clickX = x
  }

  // Answers how many clicks the moon has turned since the last answer.
  move(x: number, y: number): number {
    const distance = Math.hypot(x - this.downX, y - this.downY)
    if (distance > STILL_WIDTH) this.isStill = false

    const travel = x - this.clickX
    if (Math.abs(travel) < CLICK_WIDTH) return 0

    const clicks = Math.trunc(travel / CLICK_WIDTH)
    this.clickX = this.clickX + clicks * CLICK_WIDTH

    return clicks
  }

  // A tap is one click towards the side it landed on.
  up(): number {
    if (!this.isStill) return 0

    this.isStill = false

    return this.downX < CENTRE ? -1 : 1
  }

  cancel(): void {
    this.isStill = false
  }

  // True once for every hold.
  isHeld(now: number): boolean {
    if (!this.isStill || now - this.downAt < HOLD_MS) return false

    this.isStill = false

    return true
  }
}

export const moonTouch = new MoonTouch()
