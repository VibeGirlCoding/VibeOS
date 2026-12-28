local touch_count = 0

function onStart()
  touch_count = tonumber(vibe.readData("touches.txt")) or 0
end

function onDraw()
  vibe.clear(0x0000)
  vibe.text("Hello from SD", 12, 20, 0x07FF, 2)
  vibe.text("Tap anywhere to count", 12, 62, 0xFFFF, 1)
  vibe.text("Touches: " .. touch_count, 12, 88, 0xFFE0, 1)
end

function onTouch(x, y)
  touch_count = touch_count + 1
  vibe.writeData("touches.txt", tostring(touch_count))
end
