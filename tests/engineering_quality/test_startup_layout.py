"""Exercise Foundation 141 startup_elements geometry in landscape pixels."""
import itertools
import json
import pathlib
import unittest


class StartupLayout(unittest.TestCase):
    def test_console(self):
        path = pathlib.Path("modules/startup/postlain.startup.json")
        states = json.loads(path.read_text(encoding="utf8"))["sequence"]
        self.assertEqual([s["gate"] for s in states], [
            "timer", "host.identity.verified", "host.navigation.enter_and_ready"])
        self.assertEqual([s["state"] for s in states], ["warning", "identity", "entry"])
        for width, height in [(568, 320), (640, 360), (812, 360),
                              (1280, 720), (2436, 1080)]:
            content = min(width * .72, 920)
            for state in states:
                boxes = []
                for item in state["elements"]:
                    w = item["w"]
                    if w <= 1:
                        w *= content
                    x = (width - content) / 2 + content * item["x"]
                    if item.get("align") == "center":
                        x -= w / 2
                    y = height * item["y"]
                    self.assertTrue(0 <= x and x+w <= width and
                                    0 <= y and y+item["h"] <= height, item)
                    boxes.append((x, y, x+w, y+item["h"]))
                    if "action" in item:
                        self.assertEqual(item["type"], "button")
                for a, b in itertools.combinations(boxes, 2):
                    self.assertTrue(a[2] <= b[0] or b[2] <= a[0] or
                                    a[3] <= b[1] or b[3] <= a[1],
                                    (state["state"], width, height, a, b))


if __name__ == "__main__":
    unittest.main()
