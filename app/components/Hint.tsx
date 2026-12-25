interface HintProps {
  first: string
  second: string
}

// What the hands can do now.
export function Hint({ first, second }: HintProps) {
  return (
    <div class="hint">
      <span>{first}</span>
      <span>{second}</span>
    </div>
  )
}
