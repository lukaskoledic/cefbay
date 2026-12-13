import { createRoot } from 'react-dom/client'
import './index.css'
import App from './App'

type EFBWindow = Window & {
    xplane?: {
        efbDebug?: (json: string) => Promise<unknown>
    }
}

const reportToXPlane = (details: Record<string, unknown>): void => {
    const report = (window as EFBWindow).xplane?.efbDebug
    if (!report) return
    void report(JSON.stringify(details)).catch(() => undefined)
}

window.addEventListener('error', (event) => {
    reportToXPlane({ event: 'javascript-error', message: event.message, file: event.filename, line: event.lineno })
})

window.addEventListener('unhandledrejection', (event) => {
    reportToXPlane({ event: 'unhandled-rejection', reason: String(event.reason) })
})

const rootElement = document.getElementById('root')

if (!rootElement) {
    throw new Error('Unable to mount app: #root element not found')
}

createRoot(rootElement).render(<App />)

requestAnimationFrame(() => {
    requestAnimationFrame(() => {
        reportToXPlane({
            event: 'react-mounted',
            rootChildren: rootElement.childElementCount,
            width: window.innerWidth,
            height: window.innerHeight,
        })
    })
})
