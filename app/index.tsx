import { Display, mount } from '@geastack/core'
import { Kobo } from './components/Kobo'
import { moonTouch } from './lib/moon'
import { voyage } from './stores/Voyage'
import './styles.css'
import './kobo.css'

Display.setFrameRate(20)
Display.setTextSolidBackdrop(0x000000)

voyage.start()
mount(Kobo)

// GeaStack hands its own time over in 32 bits. That number turns negative after 25 days.
requestAnimationFrame(function loop() {
  const now = performance.now()

  voyage.tick(now)
  if (moonTouch.isHeld(now)) voyage.switchDemo()

  requestAnimationFrame(loop)
})
