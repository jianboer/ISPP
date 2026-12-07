#include "OccWidget.h"

#include <QApplication>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QDebug>

#include <Aspect_Handle.hxx>
#include <Aspect_DisplayConnection.hxx>
#include <Graphic3d_GraphicDriver.hxx>
#include <OpenGl_GraphicDriver.hxx>
#include <WNT_Window.hxx>

#include <ProjLib.hxx>
#include <ElSLib.hxx>
#include <Geom_Axis2Placement.hxx>
#include <Graphic3d_ZLayerId.hxx>
#include <gp_Ax2.hxx>
#include <Geom_Line.hxx>

#include "AIS_DraftShape.hxx"

OccWidget::OccWidget(QWidget *parent) :QWidget(parent)
{
#ifdef VIEW3D
    view3D = true;
#else
    view3D = false;
#endif

    // 1.create the viewer
    Handle(Aspect_DisplayConnection) m_display_donnection = new Aspect_DisplayConnection();
    Handle(OpenGl_GraphicDriver) aGraphicDriver = new OpenGl_GraphicDriver(m_display_donnection);
    WId window_handle =  winId();
    Handle(WNT_Window) wind = new WNT_Window((Aspect_Handle) window_handle);
    if (!wind->IsMapped())
    {
        wind->Map();
    }
    Handle(V3d_Viewer) aViewer = new V3d_Viewer(aGraphicDriver);
    aViewer->SetDefaultLights();
    aViewer->SetLightOn();

    // 2.create the view
    myView = aViewer->CreateView();
    myView->SetWindow(wind);
    myView->ChangeRenderingParams().Method = Graphic3d_RM_RASTERIZATION;
    myView->ChangeRenderingParams().IsAntialiasingEnabled = Standard_False;
    myView->SetBgGradientColors(Quantity_NOC_GRAY30,Quantity_NOC_GRAY,Aspect_GFM_VER);
#ifdef VIEW3D
    myView->SetBgGradientColors(Quantity_NOC_BLUE4,Quantity_NOC_LIGHTBLUE,Aspect_GFM_VER);
    myView->TriedronDisplay(Aspect_TOTP_LEFT_LOWER, Quantity_NOC_GOLD, 0.1, V3d_ZBUFFER);
#endif
    myView->MustBeResized();
#ifndef VIEW3D
    myView->SetProj(V3d_Zpos);
#endif

    // 3.create the context
    myContext = new AIS_InteractiveContext(aViewer);
    myContext->SetDisplayMode(AIS_Shaded, Standard_True);

    myWorldAxes = new AIS_Trihedron(new Geom_Axis2Placement(
        gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1), gp_Dir(1, 0, 0))));
    myWorldAxes->SetSize(100.0);
    myWorldAxes->SetDatumPartColor(Prs3d_DP_XAxis, Quantity_NOC_RED);
    myWorldAxes->SetDatumPartColor(Prs3d_DP_XArrow, Quantity_NOC_RED);
    myWorldAxes->SetDatumPartColor(Prs3d_DP_YAxis, Quantity_NOC_GREEN);
    myWorldAxes->SetDatumPartColor(Prs3d_DP_YArrow, Quantity_NOC_GREEN);
    myWorldAxes->SetDatumPartColor(Prs3d_DP_ZAxis, Quantity_NOC_BLUE);
    myWorldAxes->SetDatumPartColor(Prs3d_DP_ZArrow, Quantity_NOC_BLUE);
    myWorldAxes->SetTextColor(Quantity_NOC_WHITE);
    myWorldAxes->SetInfiniteState(true);
    myWorldAxes->SetZLayer(Graphic3d_ZLayerId_Topmost);
    myContext->Display(myWorldAxes, 0, -1, false);

    const gp_Dir directions[] = {gp_Dir(1, 0, 0), gp_Dir(0, 1, 0), gp_Dir(0, 0, 1)};
    const Quantity_NameOfColor colors[] = {Quantity_NOC_RED, Quantity_NOC_GREEN, Quantity_NOC_BLUE};
    for (int i = 0; i < 3; ++i) {
        myWorldAxisLines[i] = new AIS_Line(new Geom_Line(gp_Pnt(0, 0, 0), directions[i]));
        myWorldAxisLines[i]->SetColor(colors[i]);
        myWorldAxisLines[i]->SetWidth(1.0);
        myWorldAxisLines[i]->SetInfiniteState(true);
        myWorldAxisLines[i]->SetZLayer(Graphic3d_ZLayerId_Topmost);
        myContext->Display(myWorldAxisLines[i], 0, -1, false);
    }

    myContext->HighlightStyle()->SetColor(Quantity_NOC_CYAN1);
    myContext->SelectionStyle()->SetColor(Quantity_NOC_CYAN1);
    myContext->HighlightStyle(Prs3d_TypeOfHighlight_LocalDynamic)->SetColor(Quantity_NOC_CYAN1);
    myContext->HighlightStyle(Prs3d_TypeOfHighlight_LocalSelected)->SetColor(Quantity_NOC_CYAN1);

    myContext->HighlightStyle()->SetDisplayMode(1);
    myContext->SelectionStyle()->SetDisplayMode(1);
    myContext->SelectionStyle()->SetTransparency(0.2f);
    myContext->HighlightStyle()->SetTransparency(0.2f);

    myContext->MainSelector()->SetPickClosest(Standard_False);

#ifdef VIEW3D
    // 4.create the manipulator
    myManipulator = new AIS_Manipulator();
    myManipulator->SetPart (0, AIS_MM_Scaling, Standard_True);
    myManipulator->SetPart (1, AIS_MM_Rotation, Standard_True);
    myManipulator->SetPart (2, AIS_MM_Translation, Standard_True);
    myManipulator->EnableMode (AIS_MM_Translation);
    myManipulator->EnableMode (AIS_MM_Rotation);
    myManipulator->EnableMode (AIS_MM_Scaling);
#endif

    // 5.set the attribute of QWidget
    setAttribute(Qt::WA_PaintOnScreen);
    setAttribute(Qt::WA_NoSystemBackground);
    setBackgroundRole( QPalette::NoRole );
    setFocusPolicy( Qt::StrongFocus );
    setMouseTracking(true);
}

OccWidget::~OccWidget()
{
    myContext.Nullify();
    myView.Nullify();
    if(view3D) {
        myManipulator.Nullify();
    }
}

void OccWidget::setWorldAxesVisible(bool visible)
{
    if (visible) myContext->Display(myWorldAxes, 0, -1, false);
    else myContext->Erase(myWorldAxes, false);
    for (const auto& axis : myWorldAxisLines) {
        if (visible) myContext->Display(axis, 0, -1, false);
        else myContext->Erase(axis, false);
    }
    myContext->UpdateCurrentViewer();
}

void OccWidget::on_changeView(bool is3D)
{
    view3D = is3D;
    // update the view
    if(view3D) {
        myView->SetBgGradientColors(Quantity_NOC_BLUE4,Quantity_NOC_LIGHTBLUE,Aspect_GFM_VER);
        myView->TriedronDisplay(Aspect_TOTP_LEFT_LOWER, Quantity_NOC_GOLD, 0.1, V3d_ZBUFFER);
        myView->SetProj(V3d_XposYnegZpos);
    } else {
        myView->SetBgGradientColors(Quantity_NOC_GRAY30,Quantity_NOC_GRAY,Aspect_GFM_VER);
        myView->TriedronErase();
        myView->SetProj(V3d_Zpos);
    }
    myView->MustBeResized();

    // create the manipulator
    if(view3D) {
        myManipulator = new AIS_Manipulator();
        myManipulator->SetPart (0, AIS_MM_Scaling, Standard_True);
        myManipulator->SetPart (1, AIS_MM_Rotation, Standard_True);
        myManipulator->SetPart (2, AIS_MM_Translation, Standard_True);
        myManipulator->EnableMode (AIS_MM_Translation);
        myManipulator->EnableMode (AIS_MM_Rotation);
        myManipulator->EnableMode (AIS_MM_Scaling);
    } else {
        myManipulator.Nullify();
    }
}

gp_Pnt OccWidget::ConvertClickToPoint(Standard_Real x, Standard_Real y)
{
    Standard_Real  XEye,YEye,ZEye,XAt,YAt,ZAt;
    myView->Eye(XEye,YEye,ZEye);
    myView->At(XAt,YAt,ZAt);
    gp_Pnt EyePoint(XEye,YEye,ZEye);
    gp_Pnt AtPoint(XAt,YAt,ZAt);
    gp_Pnt shapePoint;
    if(EyePoint.IsEqual(AtPoint,Precision::Confusion()))
    {
        Standard_Real X,Y,Z;
        myView->Convert((int)x,(int)y,X,Y,Z);
        shapePoint.SetCoord(X,Y,Z);
    }
    else
    {
        gp_Vec EyeVector(EyePoint,AtPoint);
        gp_Dir EyeDir(EyeVector);
        gp_Pln PlaneOfTheView = gp_Pln(AtPoint,EyeDir);
        Standard_Real X,Y,Z;
        myView->Convert((int)x,(int)y,X,Y,Z);
        gp_Pnt ConvertedPoint(X,Y,Z);
        gp_Pnt2d ConvertedPointOnPlane = ProjLib::Project(PlaneOfTheView,ConvertedPoint);
        shapePoint  = ElSLib::Value(ConvertedPointOnPlane.X(),ConvertedPointOnPlane.Y(),PlaneOfTheView);
    }
    return shapePoint;
}

void OccWidget::detachManipulator()
{
    if(!myManipulator.IsNull() && myManipulator->IsAttached())
    {
        myManipulator->Detach();
        myView->Update();
    }
}

void OccWidget::paintEvent(QPaintEvent *)
{
    myView->Redraw();
}

void OccWidget::resizeEvent(QResizeEvent *)
{
    if( !myView.IsNull() )
    {
        myView->MustBeResized();
    }
}

void OccWidget::mousePressEvent(QMouseEvent *event)
{
    if(event->button()==Qt::RightButton)
    {
        if(view3D) {
            setCursor(Qt::ClosedHandCursor);
            myView->StartRotation(event->x(),event->y());
        }
        emit endPixel(event->pos().x(), event->pos().y());
    }
    else if(event->button()==Qt::LeftButton)
    {
        myContext->MoveTo(event->pos().x(),event->pos().y(),myView,Standard_True);

        if(view3D) {
            if(myManipulator->IsAttached())
                myManipulator->StartTransform(event->pos().x(),event->pos().y(),myView);
        }

        emit clearTreeItemSelectedShape();
    }
    else if(event->button() == Qt::MidButton)
    {
        setCursor(Qt::SizeAllCursor);
        myPanStartPoint = event->pos();
    }
}

void OccWidget::mouseReleaseEvent(QMouseEvent *event)
{
    unsetCursor();
    myContext->MoveTo(event->pos().x(),event->pos().y(),myView,Standard_True);

    if(event->button()==Qt::LeftButton)
    {
        if(view3D) {
            if(myManipulator->IsAttached()) {
                myManipulator->StopTransform();
                emit sceneEdited();
            }
        }

        AIS_StatusOfPick t_pick_status = AIS_SOP_NothingSelected;
        if(qApp->keyboardModifiers()==Qt::ControlModifier)
        {
            t_pick_status = myContext->ShiftSelect(true);
        }
        else
        {
            t_pick_status = myContext->Select(true);
        }

        if(t_pick_status == AIS_SOP_OneSelected || t_pick_status == AIS_SOP_SeveralSelected)
        {
            emit selectShapeChanged();
        }

        emit pickPixel(event->x(),event->y());
    }
}

void OccWidget::mouseMoveEvent(QMouseEvent *event)
{
    if(event->buttons()&Qt::RightButton)
    {
        if(view3D) {
            myView->Rotation(event->x(),event->y());
        }
    }
    else if(event->buttons()&Qt::MidButton)
    {
        myView->Pan(event->pos().x()-myPanStartPoint.x()
                    ,myPanStartPoint.y()-event->pos().y());
        myPanStartPoint = event->pos();
    }
    else if(event->buttons()&Qt::LeftButton)
    {
        if(view3D) {
            if(myManipulator->IsAttached())
            {
                myManipulator->Transform(event->pos().x(),event->pos().y(),myView);
                myView->Update();
            }
        }

        gp_Pnt pos = ConvertClickToPoint(event->x(),event->y());
        for(myContext->InitSelected();myContext->MoreSelected();myContext->NextSelected())
        {
            Handle(AIS_DraftShape) shape = Handle(AIS_DraftShape)::DownCast(myContext->SelectedInteractive());
            if(!shape.IsNull())
            {
                shape->SetLocation(pos);
                myView->Update();
            }
        }
    }
    else
    {
        myContext->MoveTo(event->pos().x(),event->pos().y(),myView,Standard_True);
        emit moveToPixel(event->pos().x(), event->pos().y());
    }
}

void OccWidget::wheelEvent(QWheelEvent *event)
{
    myView->StartZoomAtPoint(event->pos().x(),event->pos().y());
    myView->ZoomAtPoint(0, 0, event->angleDelta().y()/5, 0);
}

QPaintEngine *OccWidget::paintEngine() const
{
    return nullptr;
}
