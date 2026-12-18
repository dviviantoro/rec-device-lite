"""Off-screen pictures of the case and the electronics, drawn with VTK (comes with CadQuery)."""
import vtk


def render(items, path, azimuth=30.0, elevation=20.0, size=(1400, 1400), zoom=1.0):
    """items: (solid, (r, g, b), opacity). Camera looks at the front (+Z), Y up."""
    ren = vtk.vtkRenderer()
    ren.SetBackground(0.96, 0.96, 0.95)
    for solid, color, opacity in items:
        data = solid.toVtkPolyData(0.02, 0.1)
        tri = vtk.vtkTriangleFilter()                        # surfaces only: the mesher's own edge lines are coarse
        tri.SetInputData(data); tri.PassLinesOff(); tri.PassVertsOff()
        edges = vtk.vtkFeatureEdges()                        # outlines taken from the fine mesh instead
        clean = vtk.vtkCleanPolyData()
        clean.SetInputConnection(tri.GetOutputPort())
        edges.SetInputConnection(clean.GetOutputPort()); edges.SetFeatureAngle(35); edges.ColoringOff()
        edges.BoundaryEdgesOn(); edges.FeatureEdgesOn(); edges.ManifoldEdgesOff(); edges.NonManifoldEdgesOff()
        lines = vtk.vtkPolyDataMapper(); lines.SetInputConnection(edges.GetOutputPort()); lines.ScalarVisibilityOff()
        outline = vtk.vtkActor(); outline.SetMapper(lines)
        outline.GetProperty().SetColor(0.12, 0.12, 0.12); outline.GetProperty().SetOpacity(opacity * 0.6)
        ren.AddActor(outline)
        normals = vtk.vtkPolyDataNormals()
        normals.SetInputConnection(tri.GetOutputPort()); normals.SetFeatureAngle(30); normals.SplittingOn()
        mapper = vtk.vtkPolyDataMapper()
        mapper.SetInputConnection(normals.GetOutputPort())
        mapper.ScalarVisibilityOff()
        actor = vtk.vtkActor()
        actor.SetMapper(mapper)
        p = actor.GetProperty()
        p.SetColor(*color); p.SetOpacity(opacity); p.SetAmbient(0.25); p.SetDiffuse(0.7); p.SetSpecular(0.12); p.SetSpecularPower(20)
        ren.AddActor(actor)
    win = vtk.vtkRenderWindow()
    win.SetOffScreenRendering(1)
    win.SetMultiSamples(8)
    win.AddRenderer(ren)
    win.SetSize(*size)
    ren.ResetCamera()
    cam = ren.GetActiveCamera()
    cam.ParallelProjectionOn()
    cam.Azimuth(azimuth); cam.Elevation(elevation); cam.OrthogonalizeViewUp()
    ren.ResetCamera()
    cam.Zoom(zoom)
    ren.ResetCameraClippingRange()
    win.Render()
    grab = vtk.vtkWindowToImageFilter()
    grab.SetInput(win); grab.Update()
    out = vtk.vtkPNGWriter()
    out.SetFileName(str(path)); out.SetInputConnection(grab.GetOutputPort()); out.Write()
