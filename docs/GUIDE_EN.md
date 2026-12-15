# SimpleTools · user guide

SimpleTools adds one filter to OBS Studio, **Style**, and a panel to lay out the elements of a scene. With Style a webcam or an image gets rounded corners, a stroke, a shadow, a glow and a blur, with no masks or images made in another program. The panel **aligns**, **distributes** and **arranges** elements, gives several elements the same width or height, copies the style and the transform from one element to another and draws rulers, a grid and guides in the preview, with snapping. Everything happens inside OBS, with no connection needed.

SimpleTools is free and open source (GPL-2.0-or-later). Optional support at [yearnorth.com](https://yearnorth.com/en/simple-tools#get-plugin) or [Buy Me a Coffee](https://buymeacoffee.com/yearnorth).

## 1. Requirements

- OBS Studio **33.0.1**.
- macOS 13 or later on **Apple Silicon**, with OBS arm64.
- Windows 10/11 **x64**, or Windows ARM with native OBS ARM64 (`Windows-arm64` package) or OBS x64 under emulation (`Windows-x64` package).

## 2. Install and update

Close OBS before installing or updating.

**macOS**: unzip `SimpleTools-<version>-macOS-arm64.zip` and copy `simple-tools.plugin` to `~/Library/Application Support/obs-studio/plugins/` (in Finder: Go → Go to Folder…). The package is not notarized by Apple: if macOS blocks it, choose **Open Anyway** in **System Settings → Privacy & Security**, or run `xattr -cr ~/Library/Application\ Support/obs-studio/plugins/simple-tools.plugin` in Terminal.

**Windows**: unzip and copy the `simple-tools` folder to `C:\ProgramData\obs-studio\plugins\`. The file `C:\ProgramData\obs-studio\plugins\simple-tools\bin\64bit\simple-tools.dll` must exist. With portable OBS use the `plugins` folder in the OBS root.

To update, replace the plugin with the new version. The filter settings are saved in the scene collection and stay, as do the panel's choices.

Restart OBS: the panel is in **Docks → SimpleTools**. The **i** button shows the version.

## 3. A webcam with rounded corners in one minute

1. Right-click the webcam → **Filters**. Under **Effect Filters** press **+** and choose **SimpleTools**: it is the Style filter.
2. Under **Rounded corners** set the **Radius**, for example 24.
3. Turn on **Stroke** and pick a colour and width. Turn on **Shadow** to lift the webcam off the background.
4. Close the filters window. The webcam picture stays where it was: the source grew around it to make room for the stroke and shadow (section 4.4).

## 4. The Style filter

Style draws, from the back: shadow, outer glow, outside stroke, the source (blurred, when the blur is on), inner glow, inside stroke. Each effect is a group you turn on with its checkbox.

### 4.1 Rounded corners

With **Same radius for all corners** one **Radius** applies to all four corners. Untick it to give each corner its own radius: for example 0 at the bottom and 24 at the top, for a webcam sitting on the edge of the screen. The radius is in source pixels, before the source is scaled in the scene.

### 4.2 Stroke, shadow and glow

- **Stroke**: colour, **Width** and **Position**. **Outside** sits outside the content, **Inside** covers the edge of the content, **Center** sits halfway.
- **Shadow**: colour with opacity, **Distance**, **Angle**, **Softness** and **Spread**. The angle is where the light comes from: 90° is from above, so the shadow falls below.
- **Outer glow** and **Inner glow**: colour, **Radius** and **Intensity**. The radius is how far the glow reaches, the intensity how strong it is: 100 % is normal, less makes it fainter, up to 300 % makes it solid further from the edge.

Stroke, shadow and glow follow the rounded corners and the transparency of the source: on a PNG logo the stroke follows the shape of the logo.

### 4.3 Blur

Turn on **Blur** and choose the **Radius**, from 0 to 200 pixels. It is a Gaussian blur of the source, made before the corners and the effects: a blurred webcam still has sharp corners and a clean stroke. A solid source stays solid to its edges, with no fade into transparency. At large radii the blur works on a reduced image, so it stays light even on 4K.

### 4.4 Grow the area

With **Grow the area for stroke, shadow and glow** on (the default) the source gets the room the effects need, so they are not cut off at the edges. SimpleTools corrects the position of the element in every scene where it appears, so the content does not move; with a bounding box it grows the box too. If you turn off, hide or remove the filter, the correction is undone.

Turn **Grow the area** off on a source that fills the whole screen: there the extra room would fall outside the canvas, and the effects stay inside the content.

### 4.5 Crop

If you crop the element (Alt while dragging an edge in the preview, or **Edit Transform**), rounded corners, stroke, shadow and glow go round the part that is left, on the cut sides too. The content does not move and the crop removes the same pixels as always.

Each element follows its own crop: the same source, or the same nested scene, can appear cropped in one scene and whole in another. Where it is shown by itself (in Program, the Multiview, a projector, the filters' preview) it is always whole.

Style must be the source's last active filter: a filter after it draws the source without the element's crop, and then the crop cuts stroke and shadow as in OBS without SimpleTools.

In OBS's transitions the element stays as it is in the scene. With FlyingLayers you need 1.0.1 or later: with earlier versions, in flight the corners on the cropped side disappear and come back at the end of the transition.

## 5. The panel

The panel works on the selected elements of the scene being edited: the Preview scene when Studio Mode is on, otherwise the Program scene. A box at the bottom of the panel, always in the same place, says how many elements are selected and in which scene.

The panel is small: four square buttons one under the other, with their names beside them, **Align**, **Arrange**, **Copy and paste** and **Guides**, and the **i** button on the right. Each button opens its category's **page**, which takes the buttons' place inside the panel. The page stays open while you work in OBS, so you can try several layouts in a row; the **×** at its top right (or Esc) goes back to the four buttons. Under the page the panel always says how many elements are selected. When the panel is shorter than the page, the page scrolls vertically inside the panel: OBS's window does not change size. The wheel over a number field scrolls the panel; to change the number with the wheel, click in the field first. Hold the pointer over an icon to read its name and what it does.

### 5.1 Align

The **Align** page has:

- **Align to**, the reference, with three icons; the name of the one chosen is next to them:
  - **Canvas**: the whole frame.
  - **Selection**: the box around the selected elements. One element alone goes to the canvas.
  - **Margins**: the canvas less the **Margin**, 40 pixels at first. The Margin field is active with Margins only. Useful to keep logos away from the edge.
- **Align**: six buttons that align left, centre horizontally, right, top, centre vertically and bottom.

The reference also applies to Distribute and Arrange. SimpleTools always measures the elements' **content**: the source without the room Style adds for shadow and glow. Two webcams aligned left have the edge of the picture on the same line.

### 5.2 Arrange

The **Arrange** page has:

- **Distribute**, horizontally or vertically: the same space between the elements, with the first and the last still; with Canvas or Margins the elements go from one edge to the other. It needs at least two elements.
- **Size**: gives all selected elements the width, or the height, of the largest. Elements are not distorted and stay centred where they are.
- **Proportions**: crops the selected elements to 16:9, 4:3, 1:1, 4:5 or 9:16. The crop is the largest with those proportions, centred on what the element shows now: a webcam framed to one side stays framed that way. The content is not distorted, keeps its scale and stays centred where it was; the room Style adds for shadow and glow does not count. The proportions are those you see on the canvas. An element in a bounding box leaves it for the scale it is drawn at, so the box does not refit it (Ctrl+Z brings it back). The button with the circular arrow removes the crop. With Style as the last filter, corners, stroke and shadow follow the new crop (section 4.5): for example a 1:1 webcam with rounded corners. One undo step for all the elements.
- **Layout**: the elements are scaled up or down without distortion, as large as they can be inside the Align to reference; then they move together until they are exactly the **Spacing** apart, and the group is centred.
  - **Grid**: the rows and columns that make the elements largest. On a vertical canvas two webcams go one above the other at full width; three squares on a 16:9 canvas go in one row. A last row with fewer elements is centred. Elements take their places in reading order.
  - **In a row** and **In a column**: side by side, or one above the other.
  - **Main and column**: the largest element on the left, in about two thirds of the width; the others in a column on the right, next to it. For example slides and the speaker.
  - **Column and main**: the same, mirrored: the column on the left and the largest element on the right.
- **Spacing**: the space between one element and the next in the layouts, 20 pixels at first.

### 5.3 Copy and paste

The **Copy and paste** page has two rows, each with **Copy** and **Paste**:

- **Style**: select an element with the Style filter and press Copy. Then select one or more other elements and press Paste: their Style filter takes the same style; those without one get a new Style filter. Elements showing the same source share it, in other scenes too: the filter belongs to the source, not to the scene.
- **Transform**: as **Copy Transform** and **Paste Transform** in OBS's menu. Copy takes the selected element's position, size, rotation, bounding box and crop; Paste gives them to the selected elements.

**Copy** is active with exactly one element selected; **Paste** once you have copied something and at least one element is selected. What you copied lasts while OBS is open.

### 5.4 Groups, locked elements and undo

A selected group moves and resizes as one element; selected elements inside a group move on their own. Locked elements do not move or resize, and the panel says so. Every command is undone with OBS's **Edit → Undo**: Paste too, which restores the previous style or transform, or removes the added filter.

### 5.5 Guides

In the **Guides** page, **Show** (the eye) shows or hides everything SimpleTools draws in the preview. The lines are only for you while you compose: they never appear in Program, in recordings, in streams or in the virtual camera. In Studio Mode they are on the Preview only. They follow the preview's zoom and scrolling. When you turn on an item below, the eye comes on too.

The other rows:

- **Rulers**: two rulers in canvas pixels, at the top and on the left, **beside** the preview: the preview shrinks a little to make room, so they never cover any of it. Next to it, the button with the cross removes all dragged guides.
- **Lines**: **Thirds** (the lines that split the canvas in three), **Centre** (the two lines through the middle) and **Safe areas**, two orange rectangles centred on the canvas: the action area at 93 % for what matters, the title area at 90 % for text.
- **Grid**: on or off, with the canvas split into equal columns × rows (12 × 6 at first). Grid lines are fainter than guides.
- **Snap** (the magnet): see below.

#### Dragging guides

With the **Rulers** on:

- **New guide**: press on the top ruler and drag down for a horizontal guide, or on the left ruler and drag right for a vertical one.
- **Move a guide**: bring the pointer over it, which changes shape, and drag it. With Snap on it stops on nearby lines; otherwise on a whole pixel.
- **Remove a guide**: drag it back onto a ruler or off the canvas; it fades while it is about to go. To remove them all, use the cross next to Rulers.

Each guide is also marked in blue on the ruler.

#### Snap

With **Snap** on, **while you drag** an element in the preview its edge or centre snaps to the nearest line when it is less than 8 screen pixels away: the canvas's edges and centre, the grid, the guides, the safe areas and the edges and centres of the other visible elements. Grid and guides attract only while they are shown.

- Hold **Ctrl** (**Cmd** on a Mac) to drag without snapping, as with OBS's snapping.
- Several elements dragged together snap as one block.
- An element being resized or rotated does not snap.
- **Edit → Undo** brings the element back to where it was before the drag, in one step.
- OBS's own snapping (Settings → General → Snapping) keeps working. The two can work together; if they get in the way, turn one off.

The guides depend on how OBS's preview is built inside, so they work only with the checked OBS versions (31 to 33). With other versions the panel says they are not available; the rest of SimpleTools works anyway.

## 6. With FlyingLayers

FlyingLayers draws sources with their filters. A webcam with Style stays rounded, with stroke and shadow, inside a FlyingLayers scene. Not yet tried in real use (see [COMPATIBILITY.md](COMPATIBILITY.md)).

FlyingLayers does not animate Style: the filter belongs to the source, so the same source has the same style in every scene and it does not change during the flight.

## 7. Where the data is

The Style filter's settings are saved **in the OBS scene collection**, with the source. In the OBS configuration folder, under `plugin_config/simple-tools/`, are the panel's choices (`panel.json`: reference, margin, spacing, guides, grid and snapping). The copied style and transform last only while OBS is open.

SimpleTools messages in the OBS log start with `[simple-tools]`.

## 8. Uninstall

First remove the Style filters from your sources, so element positions go back to how they were without the added room. Then close OBS and delete `simple-tools.plugin` (macOS) or the `simple-tools` folder in `plugins` (Windows).

If you uninstall and leave the filters, elements stay offset by the room the filter added: OBS shows the source without the filter and the content moves a few pixels up and to the left.

## 9. Limits of version 0.2.3

- Dragged guides and safe areas are the same in every scene.
- Arrange starts from the elements' current size and does not remember the layout: after adding an element, press the layout again.
- Style follows the crop only when it is the source's last active filter (section 4.5).
- Style room is measured in source pixels: on a source scaled down a lot in the scene, the stroke looks thinner.
- Tried in OBS 33.0.1 on macOS (Apple Silicon) and on Windows 11 ARM with OBS x64 under emulation; not yet on a Windows x64 PC nor with HDR (see [COMPATIBILITY.md](COMPATIBILITY.md)).

## 10. Support

Write to info@yearnorth.com, attaching the OBS log (Help → Log Files → Upload Current Log File) and the SimpleTools version.

YearNorth is not affiliated with OBS Studio. OBS and its marks belong to their respective owners.
