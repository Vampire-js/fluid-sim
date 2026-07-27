import "./style.css"

const canvas = document.getElementById("canvas")
canvas.width = innerWidth
canvas.height = innerHeight
const c = canvas.getContext("2d")

const MSG_PARTICLES = 0x01
const MSG_WALLS     = 0x02

const ws = new WebSocket("ws://localhost:9002")
ws.binaryType = "arraybuffer"

let particles = []
let walls = []

ws.onmessage = (ev) => {
  const view = new DataView(ev.data)
  const type = view.getUint8(0)

  // Each record is 4 float32s = 16 bytes, starting at byte 1.
  const HEADER = 1
  const FLOATS_PER_RECORD = 4
  const RECORD_BYTES = FLOATS_PER_RECORD * 4
  const count = ((ev.data.byteLength - HEADER) / RECORD_BYTES) | 0

  if (type === MSG_PARTICLES) {
    particles = []
    for (let i = 0; i < count; i++) {
      const o = HEADER + i * RECORD_BYTES
      particles.push(new Point(
        view.getFloat32(o,      true),
        view.getFloat32(o + 4,  true),
        view.getFloat32(o + 8,  true),
        view.getFloat32(o + 12, true),
      ))
    }
  } else if (type === MSG_WALLS) {
    walls = []
    for (let i = 0; i < count; i++) {
      const o = HEADER + i * RECORD_BYTES
      walls.push({
        x: view.getFloat32(o,      true),
        y: view.getFloat32(o + 4,  true),
        w: view.getFloat32(o + 8,  true),
        h: view.getFloat32(o + 12, true),
      })
    }
  }
}

class Point {
  constructor(x, y, vx = 0, vy = 0) {
    this.x = x
    this.y = y
    this.vx = vx
    this.vy = vy
    this.rad = 3
  }
  draw() {
    c.fillStyle = "#ffffff"
    c.beginPath()
    c.arc(this.x, this.y, this.rad, 0, Math.PI * 2)
    c.fill()
  }
  update(){
    this.draw()
  }
}

const drawWalls = () => {
  c.fillStyle = "#343434"
  for (const w of walls) {
    c.fillRect(w.x, w.y, w.w, w.h)
  }
}

particles.forEach(p => p.draw())
drawWalls()

let prevTime = 0
const deltaTimes = []
const SAMPLE_SIZE = 60

const loop = (ts) => {

  if(prevTime == 0){
    prevTime = ts;
    requestAnimationFrame(loop)
    return
  }
  const deltaTime = ts - prevTime
  prevTime = ts
  deltaTimes.push(deltaTime)
  if(deltaTimes.length > SAMPLE_SIZE){
    deltaTimes.shift()
  }

  const avg = deltaTimes.reduce((sum, dt) => sum + dt, 0)/deltaTimes.length
  const fps = Math.round(1000/avg)


  c.fillStyle = "#000"
  c.fillRect(0, 0, canvas.width, canvas.height)

  c.fillStyle = 'rgba(0, 0, 0, 0.7)';
  c.fillRect(5, 5, 80, 25);
  
  c.fillStyle = 'lime';
  c.font = '16px Arial';
  c.fillText(`FPS: ${fps}`, 10, 20);

  drawWalls()
  particles.forEach(p => p.update())
  
console.log("walls", walls)

  requestAnimationFrame(loop)
}

loop()