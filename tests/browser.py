"""Browser integration test. Serve web/ on port 8123, then run with Playwright."""
import json
from playwright.sync_api import sync_playwright

with sync_playwright() as p:
    browser = p.chromium.launch(channel="chrome")
    page = browser.new_page(viewport={"width": 1250, "height": 920})
    errors = []
    page.on("pageerror", lambda e: errors.append(str(e)))
    page.on("console", lambda msg: print(msg.text[:200]))
    page.goto("http://localhost:8123")
    page.wait_for_selector("#generate:enabled")
    for field in ("#trials", "#points"):
        assert page.get_attribute(field, "max") is None
    page.screenshot(path="start.png")
    page.fill("#trials", "2")
    page.fill("#seed", "11")
    page.click("#generate")
    page.wait_for_selector("#diagram .handle")
    page.click("#next")
    page.wait_for_selector("#diagram .handle")
    page.screenshot(path="explore.png")
    page.click("#rename summary")
    page.locator("#names input").first.fill("X_{P_B}")
    page.wait_for_selector("#diagram tspan tspan")
    assert page.locator("#definitions sub sub").first.text_content() == "B"
    page.locator("#names input").first.fill("X_{BC}")
    page.wait_for_selector("#diagram tspan")
    page.context.grant_permissions(["clipboard-read","clipboard-write"])
    original = page.locator("#definitions").inner_text()
    page.click("#autoRename")
    assert page.locator("#names input").first.input_value() == "X_{BC}"
    page.click("#copyConstruction")
    page.wait_for_function("document.querySelector('#copyConstruction').textContent==='Copied!'")
    copied = page.evaluate("navigator.clipboard.readText()")
    assert "X_{BC}" in copied and "\nGoal: " in copied
    page.click("#copyProblem")
    page.wait_for_function("document.querySelector('#copyProblem').textContent==='Copied!'")
    problem = page.evaluate("navigator.clipboard.readText()")
    assert "Prove that" in problem and "X_{BC}" in problem and r"\(" in problem
    page.click("#undoRename")
    assert page.locator("#definitions").inner_text() == original
    page.click("#autoRename")
    h = page.locator("#diagram .handle").first
    h.scroll_into_view_if_needed()
    box = h.bounding_box()
    page.mouse.move(box["x"]+box["width"]/2,box["y"]+box["height"]/2)
    page.mouse.down()
    page.mouse.move(box["x"]+40,box["y"]+20,steps=4)
    page.mouse.up()
    page.wait_for_function("x => Math.abs(document.querySelector('.handle').getBoundingClientRect().x-x)>1", arg=box["x"])
    with page.expect_download() as downloaded:
        page.click("#save")
    path = downloaded.value.path()
    saved = json.loads(path.read_text())
    assert saved["selected"] == 1
    assert "filter_generalizations_" not in saved["input"]
    page.reload()
    page.wait_for_selector("#generate:enabled")
    assert page.input_value("#trials")=="2" and not page.input_value("#seed")
    page.set_input_files("#file",path)
    page.wait_for_selector("#diagram tspan")
    assert "XBC" in page.locator("#diagram").text_content()
    page.click("#undoRename")
    assert page.locator("#definitions").inner_text() == original
    page.select_option("#sort","bash")
    page.set_viewport_size({"width":390,"height":840})
    page.screenshot(path="mobile.png")
    assert page.evaluate("document.body.scrollWidth") <= 390
    page.click("#zoomIn")
    page.click("#zoomOut")
    page.click("#new")
    page.fill("#source", "triangle(A,B,C)\nM=midpoint(B,C)")
    page.fill("#trials", "1")
    page.fill("#points", "0")
    page.locator("summary",has_text="Advanced settings").click()
    page.check("#easy")
    page.set_input_files("#rewrites",{"name":"extra.rules","mimeType":"text/plain",
                                     "buffer":b"foot(A,perpendicular_bisector(A,B)) -> midpoint(A,B)"})
    page.wait_for_selector("text=Clear extra.rules")
    page.click("#generate")
    page.wait_for_selector("#diagram .handle")
    assert "midpoint" in page.locator("#definitions").inner_text()
    page.click("#filters summary")
    page.fill("#pointsMin", "4")
    assert page.locator("#list button").count()==0
    page.fill("#pointsMin", "3")
    page.check('#relations input[value="collinear"]')
    page.locator("#noMarkers").check()
    assert page.locator("#noMarkers").is_checked()==True
    assert page.locator("#list button").count()==1
    page.click("#generalizations summary")
    assert "Type A" in page.inner_text("#replacements")
    assert "M = point(line(B, C))" in page.inner_text("#replacements")
    page.click("#autoRename")
    page.click("#rename summary")
    page.locator("#names input").last.fill("X_{P_B}")
    assert page.locator("#replacements sub sub").first.text_content() == "B"
    page.click("#copyConstruction")
    page.wait_for_function("document.querySelector('#copyConstruction').textContent==='Copied!'")
    copied = page.evaluate("navigator.clipboard.readText()")
    assert "X_{P_B} = midpoint(B, C)" in copied and "Goal: collinear(B, C, X_{P_B})" in copied
    assert "point(line(" not in copied
    page.click("#clearFilters")
    assert page.locator("#noMarkers").is_checked()==False
    assert page.input_value("#sort")=="bash"
    page.click("#new")
    for base in ["quadrilateral","cyclic_quadrilateral"]:
        page.fill("#source",base+"(A,B,C,D)\nX=reflect_point(A,C)")
        page.wait_for_selector("#generate:enabled")
        assert page.locator('#symmetry option[value="A,B,C,D"]').count()==1
    page.select_option("#symmetry","A,B,C,D")
    page.click("#generate")
    page.wait_for_selector("#diagram .handle")
    page.click("#new")
    page.fill("#source","triangle(A,B,C)\nH=orthocenter(A,B,C)\nE=point(line(A,C))\nF=intersect(line(A,B),perpendicular_line(H,line(H,E)))")
    page.wait_for_selector("#generate:enabled")
    page.select_option("#symmetry","B,C,E,F")
    page.click("#generate")
    page.wait_for_selector("#diagram .handle")
    page.click("#new")
    page.fill("#source","A=point()\nB=point()\nC=point()\nD=point(circumcircle(A,B,C))")
    page.wait_for_selector("#generate:enabled")
    page.select_option("#symmetry","A,D")
    page.click("#generate")
    page.wait_for_selector('#diagram .handle[data-id="4"]')
    assert "point(" in page.locator("#definitions").inner_text()
    page.click("#new")
    page.fill("#source","\n# comment\ntriangle(A,B,C)\nE=point(line(A,C))\nF=circumcenter(A,C,E)")
    message = "invalid or degenerate construction on line 5"
    page.locator("#discovery", has_text=message).wait_for()
    page.click("#generate")
    page.locator("#error", has_text=message).wait_for()
    page.fill("#source","triangle(A,B,C)\nl=line(B,C)\nw=incircle(A,B,C)")
    page.locator("summary",has_text="Coincidences to detect").click()
    assert page.input_value("#mixedCircles")=="256"
    page.fill("#mixedCircles","0")
    page.select_option("#tangencies","explicit")
    page.wait_for_selector("#generate:enabled")
    page.click("#generate")
    page.locator("#list button").filter(has_text="tangent_line").first.click()
    page.wait_for_selector("#diagram .contact")
    page.uncheck("#contacts")
    assert not page.locator("#diagram .contact").count()
    page.check("#contacts")
    page.wait_for_selector("#diagram .contact")
    page.reload()
    page.wait_for_selector("#generate:enabled")
    assert page.input_value("#mixedCircles")=="0"
    page.fill("#source","triangle(A,B,C)\nM=midpoint(B,C)")
    page.locator("summary",has_text="Advanced settings").click()
    assert page.is_visible("#filterA") and page.is_visible("#filterB")
    page.check("#filterA")
    page.click("#generate")
    page.wait_for_selector("#list")
    assert page.locator("#list button").count()==0
    page.click("#new")
    page.uncheck("#filterA")
    page.check("#filterB")
    page.click("#generate")
    page.wait_for_selector("#generalizations summary")
    page.reload()
    assert page.is_checked("#filterB") and not page.is_checked("#filterA")
    # Switching between the two kinds must update the diagram, text,
    # markers and curve annotations without creating another list row.
    page.fill("#source", "triangle(A,B,C)\nl=perpendicular_line(A,line(A,B))\nw=circle(B,A)\nv=diameter(A,B)")
    page.locator("summary",has_text="Advanced settings").click()
    page.uncheck("#filterB")
    page.check("#easy")
    page.wait_for_selector("#generate:enabled")
    page.select_option("#symmetry", "")
    page.click("#generate")
    page.locator("#list button").filter(has_text="tangent_").first.click()
    page.locator("#alternatives summary").click()
    assert page.locator("#equivs button").count()==3
    for kind in ["tangent_line", "tangent_circle"]:
        choice = page.locator("#equivs button").filter(has_text=kind).first
        if choice.is_enabled():
            choice.click()
        assert kind in page.inner_text("#claim")
        page.wait_for_selector("#diagram .contact")
        assert page.locator("#incidences").is_hidden()
        assert page.text_content("#curveList")==""
        assert ("internally tangent" in page.inner_text("#tags")) == (kind=="tangent_circle")
        assert "is tangent to" in page.text_content("#problem")
    # A direction uses a line expression instead of a named object. Its
    # heading must not interrupt the rendering of the following sections.
    saved.update(selected=0, labels={"0":{"1":"X_B"}}, manual={}, positions={}, text="""triangle
A given P
B given P
C given P
l line L 1 2
F foot P 0 3
M midpoint P 1 2

(line(A, F)) perp (line(B, C)) [asymmetric] num_points(4) [generalization A: A = point()] [generalization A: F = point(perpendicular_line(A, l))] bash(1)
  equivalent: angle(A, F, B) = angle(C, F, A)
  curve: line #1 line(B, C) known(B, C, F, M)
""")
    page.click("#new")
    page.set_input_files("#file", {"name":"direction.json","mimeType":"application/json",
                                    "buffer":json.dumps(saved).encode()})
    page.wait_for_selector("#incidences summary")
    assert page.locator("#curveList h3").first.text_content()=="Line(XB, C)"
    assert page.locator("#replacements > div").count()==2
    assert page.locator("#equivs button").count()==2
    page.locator("#alternatives summary").click()
    page.locator("#equivs button").last.click()
    assert "angle(" in page.inner_text("#claim")
    assert not errors, errors
    browser.close()
