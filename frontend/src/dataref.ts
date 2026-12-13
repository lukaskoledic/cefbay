const CALL_TIMEOUT_MS = 5000

function xplaneCall(name: string, arg: unknown): Promise<unknown | null> {
    if (typeof window === 'undefined' || !(window as any).xplane || typeof (window as any).xplane[name] !== 'function') {
        return Promise.resolve(null)
    }

    return new Promise((resolve) => {
        const timer = setTimeout(() => resolve(null), CALL_TIMEOUT_MS)
        const xplane = (window as any).xplane
        try {
            Promise.resolve(xplane[name](arg)).then((result: unknown) => {
                clearTimeout(timer)
                resolve(result ?? null)
            }).catch(() => {
                clearTimeout(timer)
                resolve(null)
            })
        } catch {
            clearTimeout(timer)
            resolve(null)
        }
    })
}

export interface DatarefValue {
    name: string
    value: number | null
}

export function getDataref(name: string): Promise<number | null> {
    return xplaneCall('getDataref', name).then((result) => {
        if (result === null || result === 'null') return null
        const parsed = Number(result)
        return Number.isNaN(parsed) ? null : parsed
    })
}

export function setDataref(name: string, value: number): Promise<boolean> {
    return xplaneCall('setDataref', { name, value }).then((result) => {
        return result === true || result === 'true'
    })
}

export interface PollingDataref {
    name: string
    value: number | null
    intervalMs: number
}

export class DatarefPoller {
    private refs: Map<string, { value: number | null; intervalMs: number; timer: any; lastValue: number | null }> = new Map()
    private listeners: Map<string, Set<(value: number | null) => void>> = new Map()

    add(name: string, intervalMs: number): void {
        if (this.refs.has(name)) return
        this.refs.set(name, { value: null, intervalMs, timer: null, lastValue: null })
        this.poll(name)
    }

    remove(name: string): void {
        const ref = this.refs.get(name)
        if (ref && ref.timer) {
            clearTimeout(ref.timer)
        }
        this.refs.delete(name)
        this.listeners.delete(name)
    }

    get(name: string): number | null {
        return this.refs.get(name)?.value ?? null
    }

    subscribe(name: string, listener: (value: number | null) => void): () => void {
        if (!this.listeners.has(name)) {
            this.listeners.set(name, new Set())
        }
        this.listeners.get(name)!.add(listener)
        return () => {
            this.listeners.get(name)?.delete(listener)
        }
    }

    private async poll(name: string): Promise<void> {
        const ref = this.refs.get(name)
        if (!ref) return

        const value = await getDataref(name)
        const current = this.refs.get(name)
        if (!current) return

        current.value = value
        if (value !== current.lastValue) {
            current.lastValue = value
            this.listeners.get(name)?.forEach((listener) => listener(value))
        }

        current.timer = setTimeout(() => this.poll(name), ref.intervalMs)
    }
}

export const datarefPoller = new DatarefPoller()
