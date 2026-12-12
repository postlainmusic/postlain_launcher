"""Exercise Startup manifest geometry in landscape pixels."""
import itertools
import json
import pathlib
import unittest


class StartupLayout(unittest.TestCase):
    def test_console(self):
        path = pathlib.Path("modules/startup/postlain.startup.json")
        manifest = json.loads(path.read_text(encoding="utf8"))
        states = manifest["sequence"]
        self.assertEqual(manifest["version"], 18)
        self.assertEqual(manifest["minimum_foundation_release"], 142)
        background = manifest["background"]
        self.assertEqual(background["palette"],
                         ["#050509", "#102B72", "#3C2B9A", "#5267FF", "#6B3DF0"])
        self.assertGreater(background["motion_intensity"], 0)
        self.assertGreater(background["motion_speed_hz"], 0)
        self.assertGreater(background["wave_cycles_x"], 0)
        self.assertGreater(background["wave_cycles_y"], 0)
        self.assertEqual([s["gate"] for s in states], [
            "timer", "timer", "host.identity.verified", "host.navigation.enter_and_ready"])
        self.assertEqual([s["state"] for s in states],
                         ["boot_logo", "warning", "identity", "entry"])
        self.assertFalse(states[0].get("condition"))
        self.assertTrue(all(s["condition"] == "first_run" for s in states[1:3]))
        warning = next(s for s in states if s["state"] == "warning")
        notice = next(e for e in warning["elements"] if e["key"] == 20)
        self.assertEqual(notice["text"],
                         "Sản phẩm này không phải là thuốc và không có tác dụng thay thế thuốc chữa bệnh")
        self.assertTrue(notice["wrap"])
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
