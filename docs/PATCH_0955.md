# 0955 — Interior ellipsoid camera

The runtime renderer projects a single geodesic-polar grid on an ellipsoid,
viewed from a camera inside the surface. The chart has no latitude/longitude
pinches; equal curvature controls yield elliptical density contours. Horizontal and vertical
curvature shrink the two radii independently. Camera depth moves the camera
along Z (-90 is rearward); vertical FOV controls focal length without screen
edge normalization. No 0951–0954 screen-space morph is used in the runtime.
The angular lattice extends toward the rear pole; invalid/behind-camera points
are rejected and grid segments clipped to the logical viewport. Glyphs share
this projection. Existing mathematical helpers remain for historical tests,
not as selectable render modes. V10 retains the V9 field layout, migrates
unused camera controls to -85/85 degrees, and ignores the old diagonal value.
The factory preset and CRT assets are untouched. Visual calibration remains
necessary; zero curvature selects the widest ellipsoid, not a flat plane.
