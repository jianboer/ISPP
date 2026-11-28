#include "MainWindow.h"
#include "AIS_Shape.hxx"
#include "RobotLink.h"
#include "SARibbonBar.h"
#include "SARibbonCategory.h"
#include "SARibbonPannel.h"
#include "SARibbonMenu.h"
#include "SARibbonApplicationButton.h"

#include <BRepBuilderAPI_Transform.hxx>
#include <Standard_Failure.hxx>
#include <QFileDialog>
#include <QMessageBox>
#include <QColorDialog>
#include <QInputDialog>
#include <QToolBar>
#include <QDockWidget>
#include <QTableView>
#include <QLabel>
#include <QGridLayout>
#include <QPushButton>
#include <QDebug>

#include <gp_Circ.hxx>
#include <gp_Sphere.hxx>
#include <Geom_Line.hxx>
#include <Geom_Circle.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <Geom_SphericalSurface.hxx>
#include <GC_MakeArcOfCircle.hxx>

#include "DesignCommand3D.h"
#include "DesignCommand.h"
#include "DrawCommand.h"
#include "TopoDS_Vertex.hxx"
#include "ModelMaker.hpp"
#include "BasicModeling.hpp"
#include "MyCreation.hpp"
#include "qapplication.h"

#include <StlAPI_Reader.hxx>
#include <STEPControl_Reader.hxx>
#include <IGESControl_Reader.hxx>
#include <BRep_Builder.hxx>
#include <BRepTools.hxx>
#include <STEPControl_Writer.hxx>
#include <IGESControl_Writer.hxx>

#include "Robot.h"
#include "RobotCreator.h"

MainWindow::MainWindow(QWidget *par) :
    SARibbonMainWindow(par),
    myWorkRobot(nullptr)
{
    setWindowTitle("ISPP");
}

MainWindow::~MainWindow()
{
    delete myWorkRobot;
}

void MainWindow::initFunction()
{
    occWidget = new OccWidget(this);
    setCentralWidget(occWidget);

    // 选中形状时，通过此获取选中的形状信息
    connect(occWidget, &OccWidget::selectShapeChanged, this, &MainWindow::onShapeSelected);

    // 设置信息栏
    entityInfo = new QTextEdit(this);
    entityInfo->setMinimumWidth(200);
    QDockWidget* dock = new QDockWidget(this);
    dock->setWidget(entityInfo);
    this->addDockWidget(Qt::LeftDockWidgetArea, dock);

    group3D = new QActionGroup(this);
    group3D->setExclusive(false);
}

/* TODO: 完成工具栏中功能 */
void MainWindow::initToolBar()
{
    toolBar_view = new QToolBar("视图",this);
    toolBar_view->setAllowedAreas(Qt::TopToolBarArea);

    QAction *act = new QAction(QIcon(":/icons/Axo.png"),"重置视图",this);
    act->setActionGroup(group3D);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=](){
        occWidget->GetView()->SetProj(V3d_XposYnegZpos);
        occWidget->GetView()->FitAll();
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/Left.png"),"左视图",this);
    act->setActionGroup(group3D);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=](){
        occWidget->GetView()->SetProj(V3d_Xneg);
        occWidget->GetView()->FitAll();
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/Right.png"),"右视图",this);
    act->setActionGroup(group3D);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=](){
        occWidget->GetView()->SetProj(V3d_Xpos);
        occWidget->GetView()->FitAll();
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/Front.png"),"前视图",this);
    act->setActionGroup(group3D);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=](){
        occWidget->GetView()->SetProj(V3d_Yneg);
        occWidget->GetView()->FitAll();
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/Back.png"),"后视图",this);
    act->setActionGroup(group3D);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=](){
        occWidget->GetView()->SetProj(V3d_Ypos);
        occWidget->GetView()->FitAll();
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/Top.png"),"顶视图",this);
    act->setActionGroup(group3D);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=](){
        occWidget->GetView()->SetProj(V3d_Zpos);
        occWidget->GetView()->FitAll();
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/Bottom.png"),"底视图",this);
    act->setActionGroup(group3D);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=](){
        occWidget->GetView()->SetProj(V3d_Zneg);
        occWidget->GetView()->FitAll();
    });
    toolBar_view->addAction(act);

    toolBar_view->addSeparator();

    act = new QAction(QIcon(":/icons/view_shade.png"),"显示模式",this);
    act->setActionGroup(group3D);
    connect(act,&QAction::triggered,this,[=](){
        if(occWidget->GetContext()->DisplayMode() == AIS_Shaded)
        {
            act->setIcon(QIcon(":/icons/view_wire.png"));
            /* Your code here */
            occWidget->GetContext()->SetDisplayMode(AIS_WireFrame,Standard_True);
            act->setIcon(QIcon(":/icons/view_wire.png"));
        }
        else
        {
            act->setIcon(QIcon(":/icons/view_shade.png"));
            /* Your code here */
            occWidget->GetContext()->SetDisplayMode(AIS_Shaded,Standard_True);
            act->setIcon(QIcon(":/icons/view_shade.png"));
        }
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/color_tool.png"),"设置颜色",this);
    connect(act,&QAction::triggered,this,&MainWindow::on_setItemColor);
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/alpha.png"),"设置透明度",this);
    connect(act,&QAction::triggered,this,[=]() {
        occWidget->GetContext()->InitSelected();
        if(occWidget->GetContext()->HasSelectedShape()) {
            double a = QInputDialog::getDouble(this, "透明度", "", 0, 0.0, 1.0);
            Handle(AIS_InteractiveObject) Current = occWidget->GetContext()->SelectedInteractive() ;
            Current->SetTransparency(a);
        }
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/hide.png"),"隐藏选中模型",this);
    connect(act,&QAction::triggered,this,&MainWindow::on_deleteSelected);
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/display.png"),"显示隐藏的模型",this);
    connect(act,&QAction::triggered,this,&MainWindow::on_displayDelete);
    toolBar_view->addAction(act);

    toolBar_view->addSeparator();

    act = new QAction(QIcon(":/icons/selectReset.png"),"重置选择",this);
    connect(act,&QAction::triggered,this,[=](){
        BasicModeling::selection_activate(0, occWidget->GetContext());
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/selectPnt.png"),"选择点",this);
    connect(act,&QAction::triggered,this,[=](){
        BasicModeling::selection_activate(1, occWidget->GetContext());
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/selectEdge.png"),"选择边",this);
    connect(act,&QAction::triggered,this,[=](){
        BasicModeling::selection_activate(2, occWidget->GetContext());
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/selectFace.png"),"选择面",this);
    connect(act,&QAction::triggered,this,[=](){
        BasicModeling::selection_activate(3, occWidget->GetContext());
    });
    toolBar_view->addAction(act);
    act = new QAction(QIcon(":/icons/selectSolid.png"),"选择实体",this);
    act->setActionGroup(group3D);
    connect(act,&QAction::triggered,this,[=](){
        BasicModeling::selection_activate(4, occWidget->GetContext());
    });
    toolBar_view->addAction(act);

    this->addToolBar(Qt::TopToolBarArea,toolBar_view);
}

void MainWindow::initRibbon()
{
    SARibbonBar *ribbon = ribbonBar();
    ribbon->applitionButton()->setVisible(false);

    SARibbonCategory* categoryStart = ribbon->addCategoryPage("开始");
    createCategoryStart(categoryStart);
    SARibbonCategory* categoryDoc = ribbon->addCategoryPage("文件");
    createCategoryDoc(categoryDoc);
    SARibbonCategory* categoryDraw = ribbon->addCategoryPage("绘制");
    createCategoryDraw(categoryDraw);
    SARibbonCategory* categorDesign = ribbon->addCategoryPage("设计");
    createCategoryDesign(categorDesign);
    SARibbonCategory* categoryControl = ribbon->addCategoryPage("控制");
    createCategoryControl(categoryControl);
    SARibbonCategory* categoryView = ribbon->addCategoryPage("视图");
    createCategoryView(categoryView);
    SARibbonCategory* categoryHelp = ribbon->addCategoryPage("帮助");
    createCategoryHelp(categoryHelp);
}

void MainWindow::createCategoryStart(SARibbonCategory *page)
{
    SARibbonPannel* pannel = page->addPannel("");

    QAction* act2D = new QAction(this);
    QAction* act3D = new QAction(this);

    act2D->setIcon(QIcon(":/icons/2d.png"));
    act2D->setText("2D");
    pannel->addLargeAction(act2D);
    connect(act2D,&QAction::triggered,this,[=]() {
        occWidget->GetContext()->RemoveAll(true);
        occWidget->stopActionHandler();
        occWidget->on_changeView(false);

        act3D->setEnabled(true);
        group3D->setEnabled(false);
        act2D->setEnabled(false);
    });

    pannel->addSeparator();

    act3D->setIcon(QIcon(":/icons/3d_color.png"));
    act3D->setText("3D");
    pannel->addLargeAction(act3D);
    connect(act3D,&QAction::triggered,this,[=]() {
        occWidget->GetContext()->RemoveAll(true);
        occWidget->stopActionHandler();
        occWidget->on_changeView(true);

        act2D->setEnabled(true);
        group3D->setEnabled(true);
        act3D->setEnabled(false);
    });

#ifndef VIEW3D
    act2D->setEnabled(false);
    group3D->setEnabled(false);
#endif
}

void MainWindow::createCategoryDoc(SARibbonCategory *page)
{
    SARibbonPannel* pannel = page->addPannel("");

    QAction* act = new QAction(this);
    act->setIcon(QIcon(":/icons/import.png"));
    act->setText("导入");
    pannel->addLargeAction(act);
    connect(act,&QAction::triggered,this,&MainWindow::on_importModel);

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/export.png"));
    act->setText("导出");
    pannel->addLargeAction(act);
    connect(act,&QAction::triggered,this,&MainWindow::on_exportModel);

    pannel = page->addPannel("");

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/import_robot.png"));
    act->setText("导入机器人");
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    connect(act,&QAction::triggered,this,&MainWindow::on_importRobot);
}

/* TODO: 完成画图按钮功能 */
void MainWindow::createCategoryDraw(SARibbonCategory *page)
{
    SARibbonPannel* pannel = page->addPannel("");

    QAction* act = new QAction(this);
    act->setIcon(QIcon(":/icons/point.png"));
    act->setText("画点");
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawPointCommand* cmd = new DrawPointCommand(occWidget, this);
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/line.png"));
    act->setText("画线");
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawLineCommand* cmd = new DrawLineCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [=](QString info, Handle(AIS_Shape) anAIS){
            entityInfo->setText(info);
            m_displayedShapes.append(anAIS);
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/circle.png"));
    act->setText("画圆");
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawCircCommand* cmd = new DrawCircCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [=](QString info, Handle(AIS_Shape) anAIS){
            entityInfo->setText(info);
            m_displayedShapes.append(anAIS);
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/ellipse.png"));
    act->setText("画椭圆");
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawElipsCommand* cmd = new DrawElipsCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [=](QString info, Handle(AIS_Shape) anAIS){
            entityInfo->setText(info);
            m_displayedShapes.append(anAIS);
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/spline.png"));
    act->setText("画样条");
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawSplineCommand* cmd = new DrawSplineCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [=](QString info, Handle(AIS_Shape) anAIS){
            entityInfo->setText(info);
            m_displayedShapes.append(anAIS);
        });
    });

    pannel = page->addPannel("");

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/box.png"));
    act->setText("画长方体");
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawBoxCommand* cmd = new DrawBoxCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [=](QString info, Handle(AIS_Shape) anAIS){
            entityInfo->setText(info);
            m_displayedShapes.append(anAIS);
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/cylinder.png"));
    act->setText("画圆柱体");
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawCylinderCommand* cmd = new DrawCylinderCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [=](QString info, Handle(AIS_Shape) anAIS){
            entityInfo->setText(info);
            m_displayedShapes.append(anAIS);
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/cone.png"));
    act->setText("画圆锥体");
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawConeCommand* cmd = new DrawConeCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [=](QString info, Handle(AIS_Shape) anAIS){
            entityInfo->setText(info);
            m_displayedShapes.append(anAIS);
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/sphere.png"));
    act->setText("画球体");
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawSphereCommand* cmd = new DrawSphereCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [=](QString info, Handle(AIS_Shape) anAIS){
            entityInfo->setText(info);
            m_displayedShapes.append(anAIS);
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/torus.png"));
    act->setText("画圆环体");
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawTorusCommand* cmd = new DrawTorusCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [=](QString info, Handle(AIS_Shape) anAIS){
            entityInfo->setText(info);
            m_displayedShapes.append(anAIS);
        });
    });

    pannel = page->addPannel("");

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/model.png"));
    act->setText("自定义模型");
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    connect(act,&QAction::triggered,this,[=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        TopoDS_Shape myDesignShape = MyCreation::MyDesign();
        Handle(AIS_Shape) anAisDesign = new AIS_Shape(myDesignShape);
        m_displayedShapes.append(anAisDesign);
        occWidget->GetContext()->Display(anAisDesign, true);
        occWidget->GetView()->FitAll();
    });
}

/* TODO: 完成设计按钮功能 */
void MainWindow::createCategoryDesign(SARibbonCategory *page)
{
    SARibbonPannel* pannel = page->addPannel("");

    QAction* act = new QAction(this);
    act->setIcon(QIcon(":/icons/dispersion.png"));
    act->setText("离散");
    pannel->addLargeAction(act);
    /* Your code here */
    // 设置按钮功能
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DispersionCommand* cmd = new DispersionCommand(occWidget, this);
        connect(cmd, &DesignCommand::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/poler.png"));
    act->setText("求极值");
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        ExtremCommand* cmd = new ExtremCommand(occWidget, this);
        connect(cmd, &DesignCommand::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/project2curve.png"));
    act->setText("投影到线");
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        Project2CurveCommand* cmd = new Project2CurveCommand(occWidget, this);
        connect(cmd, &DesignCommand::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    pannel = page->addPannel("");

    act = new QAction(this);
    act->setText("交");
    act->setIcon(QIcon(":/icons/&.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        BoolDesignCommand* cmd = new BoolDesignCommand(1,occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);
    act->setText("并");
    act->setIcon(QIcon(":/icons/U.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        BoolDesignCommand* cmd = new BoolDesignCommand(0,occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);
    act->setText("差");
    act->setIcon(QIcon(":/icons/-.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        BoolDesignCommand* cmd = new BoolDesignCommand(2,occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/transform.png"));
    act->setText("变换");
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    // 为所选择形体附着操控器，使得该形体能被手动缩放、旋转、平移
    // 若未选择形体，则取消操控器附着
    connect(act,&QAction::triggered,this,[=]() {
        // TransformCommand* cmd = new TransformCommand(occWidget, this);
        occWidget->stopActionHandler();
        occWidget->GetContext()->InitSelected();
        if(occWidget->GetContext()->HasSelectedShape()) {
            Handle(AIS_InteractiveObject) Current = occWidget->GetContext()->SelectedInteractive() ;
            occWidget->GetManipulator()->Attach(Current);
            occWidget->GetView()->Update();
        } else {
            occWidget->detachManipulator();
            occWidget->GetView()->Update();
        }
    });

    act = new QAction(this); // 先点击按钮，后选择元素
    act->setText("投影到面");
    act->setIcon(QIcon(":/icons/project2face.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        Project2FaceCommand* cmd = new Project2FaceCommand(occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);  // 先选择元素，后点击按钮
    act->setText("圆角");
    act->setIcon(QIcon(":/icons/fillet.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        FilletCommand* cmd = new FilletCommand(occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);  // 先选择元素，后点击按钮
    act->setText("倒角");
    act->setIcon(QIcon(":/icons/corner.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        ChamferCommand* cmd = new ChamferCommand(occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    pannel = page->addPannel("");

    act = new QAction(this);  // 先选择元素，后点击按钮
    act->setText("移动");
    act->setIcon(QIcon(":/icons/translate.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        TranslateCommand* cmd = new TranslateCommand(occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);  // 先选择元素，后点击按钮
    act->setText("旋转");
    act->setIcon(QIcon(":/icons/rotate.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        RotateCommand* cmd = new RotateCommand(occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);  // 先选择元素，后点击按钮
    act->setText("缩放");
    act->setIcon(QIcon(":/icons/scale.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        ScaleCommand* cmd = new ScaleCommand(occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);  // 先选择元素，后点击按钮
    act->setText("镜像");
    act->setIcon(QIcon(":/icons/mirror.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        MirrorCommand* cmd = new MirrorCommand(occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);  // 先选择元素，后点击按钮
    act->setText("偏移");
    act->setIcon(QIcon(":/icons/offset.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        OffsetCommand* cmd = new OffsetCommand(occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });
}

/* TODO: 完成控制按钮功能 */
void MainWindow::createCategoryControl(SARibbonCategory *page)
{
    SARibbonPannel* pannel = page->addPannel("");

    QAction* act = new QAction(this);
    act->setText("开始仿真");
    act->setIcon(QIcon(":/icons/emulate.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */


    act = new QAction(this);
    act->setText("重置仿真");
    act->setIcon(QIcon(":/icons/reset.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */

}

void MainWindow::createCategoryView(SARibbonCategory *page)
{
}

void MainWindow::createCategoryHelp(SARibbonCategory *page)
{
}

void MainWindow::creatOperationDock(Robot* myRobot) {
QSlider asilder;
QPushButton botton;
QLabel label;
QLineEdit textEdit;
}

/* TODO: 导入模型 */
void MainWindow::on_importModel()
{
    QString modelFileName = QFileDialog::getOpenFileName(this,tr("选择模型文件"),"","*.step *.STEP *.stp *.STP\n"
                                                                                  "*.iges *.IGES *.igs *.IGS\n"
                                                                                  "*.stl *.STL\n"
                                                                                  "*.brep *.brp");
    if (modelFileName.isEmpty())
        return;

    Handle(AIS_InteractiveContext) context = occWidget->GetContext();
    TopoDS_Shape aShape;

    if (modelFileName.endsWith(".step") || modelFileName.endsWith(".STEP") ||
        modelFileName.endsWith(".stp") || modelFileName.endsWith(".STP"))
    {
        STEPControl_Reader aReader;
        if (aReader.ReadFile(modelFileName.toUtf8().constData()) == IFSelect_RetDone)
        {
            aReader.TransferRoots();
            aShape = aReader.OneShape();
        }
    }
    else if (modelFileName.endsWith(".iges") || modelFileName.endsWith(".IGES") ||
             modelFileName.endsWith(".igs") || modelFileName.endsWith(".IGS"))
    {
        IGESControl_Reader aReader;
        if (aReader.ReadFile(modelFileName.toUtf8().constData()) == IFSelect_RetDone)
        {
            aReader.TransferRoots();
            aShape = aReader.OneShape();
        }
    }
    else if (modelFileName.endsWith(".stl") || modelFileName.endsWith(".STL"))
    {
        StlAPI_Reader reader;
        if (!reader.Read(aShape, modelFileName.toUtf8().constData()))
        {
            QMessageBox::warning(this, tr("Error"), tr("Failed to load STL file."));
            return;
        }
    }
    else if (modelFileName.endsWith(".brep") || modelFileName.endsWith(".brp"))
    {
        BRep_Builder aBuilder;
        if (!BRepTools::Read(aShape, modelFileName.toUtf8().constData(), aBuilder))
        {
            QMessageBox::warning(this, tr("Error"), tr("Failed to load BREP file."));
            return;
        }
    }

    if (!aShape.IsNull())
    {
        Handle(AIS_Shape) aisShape = new AIS_Shape(aShape);
        context->Display(aisShape, Standard_True);
        context->SetCurrentObject(aisShape, true);
        m_displayedShapes.append(aisShape);
        occWidget->GetView()->FitAll();
        context->UpdateCurrentViewer();
    }
}

/* TODO: 导出模型 */
void MainWindow::on_exportModel()
{
    Handle(AIS_InteractiveContext) context = occWidget->GetContext();
    if (context.IsNull()) return;
    context->InitSelected();
    if (context->NbSelected() != 1 || !context->HasSelectedShape()) {
        QMessageBox::information(this, tr("提示"), tr("请选择一个需要导出的模型。"));
        return;
    }

    Handle(AIS_Shape) aisShape = Handle(AIS_Shape)::DownCast(context->SelectedInteractive());
    if (aisShape.IsNull() || aisShape->Shape().IsNull()) return;

    QString modelFileName = QFileDialog::getSaveFileName(this,tr("选择要保存的位置"),"","*.step *.STEP *.stp *.STP\n"
                                                                                "*.iges *.IGES *.igs *.IGS\n"
                                                                                "*.brep");
    if(modelFileName.isEmpty())
        return;

    try {
        TopoDS_Shape shapeToExport = aisShape->Shape();
        if (aisShape->HasTransformation()) {
            shapeToExport = BRepBuilderAPI_Transform(
                shapeToExport, aisShape->Transformation(), true).Shape();
        }
        const QByteArray path = modelFileName.toUtf8();
        bool written = false;
        if (modelFileName.endsWith(".step", Qt::CaseInsensitive) ||
        modelFileName.endsWith(".stp", Qt::CaseInsensitive))
        {
            STEPControl_Writer writer;
            if (writer.Transfer(shapeToExport, STEPControl_AsIs) == IFSelect_RetDone)
                written = writer.Write(path.constData()) == IFSelect_RetDone;
        }
        else if (modelFileName.endsWith(".iges", Qt::CaseInsensitive) ||
             modelFileName.endsWith(".igs", Qt::CaseInsensitive))
        {
            IGESControl_Writer writer;
            if (writer.AddShape(shapeToExport)) written = writer.Write(path.constData());
        }
        else if (modelFileName.endsWith(".brep", Qt::CaseInsensitive)) {
            written = BRepTools::Write(shapeToExport, path.constData());
        }
        if (!written)
            QMessageBox::warning(this, tr("导出失败"), tr("请检查模型、文件扩展名和保存路径。"));
    } catch (const Standard_Failure&) {
        QMessageBox::warning(this, tr("导出失败"), tr("模型转换失败，请检查所选模型。"));
    }
}

/* TODO: 导入机器人 */
void MainWindow::on_importRobot()
{
    QString fileName = QFileDialog::getOpenFileName(this,tr("选择机器人文件"),"","*.json");
    if(fileName.isEmpty())
        return;

    // Remove Existing Robot
    if (myWorkRobot) {
        for (RobotLink* link : myWorkRobot->GetLinks()) {
            if (!link->RShape.IsNull())
                occWidget->GetContext()->Remove(link->RShape, Standard_False);
        }
        delete myWorkRobot;
        myWorkRobot = nullptr;
        occWidget->GetContext()->UpdateCurrentViewer();
    }

    // Create New Robot
    Robot* newrobot = new Robot();
    RobotCreator creator(fileName);
    creator.SetInput(newrobot);
    creator.run();

    QVector<RobotLink*> links = newrobot->GetLinks();
    if (links.size() != newrobot->GetDOF() + 1) {
        QMessageBox::warning(this, tr("错误"), tr("机器人 link 数量与 DOF 不匹配！"));
        delete newrobot;
        return;
    }

    // Display Robot
    for (RobotLink* link : links) {
        if (!link->RShape.IsNull())
            occWidget->GetContext()->Display(link->RShape, Standard_False);
    }

    myWorkRobot = newrobot;

    // Set Robot Position：用 JSON 里的初始 Posture 做一次正运动学
    QVector<double> position = myWorkRobot->GetNewPosture();
    if (!position.isEmpty())
        myWorkRobot->PerformFK(position);

    occWidget->GetView()->FitAll();
    occWidget->GetContext()->UpdateCurrentViewer();
}

/* TODO: 显示所有图形 */
void MainWindow::on_displayDelete()
{
    /* Your code here */
    // Display All
    const auto context = occWidget->GetContext();
    for (const auto& shape : m_displayedShapes) {
        if (!shape.IsNull()) context->Display(shape, false);
    }
    context->UpdateCurrentViewer();
}

/* TODO: 隐藏所选图形 */
void MainWindow::on_deleteSelected()
{
    /* Your code here */
    // Erase Selected
    occWidget->GetContext()->EraseSelected(true);
}

/* TODO: 设置颜色 */
void MainWindow::on_setItemColor()
{
    occWidget->GetContext()->InitSelected();
    if(occWidget->GetContext()->HasSelectedShape())
    {
        /* Your code here */

    }
    else
    {
        QMessageBox::critical(this,tr("错误"),tr("选择对象后再操作!"));
    }
}

/* TODO: 显示所选图形信息 */
void MainWindow::onShapeSelected()
{
    /* Your code here */
    // 获取AIS可交互环境

    // 初始化已选形状

    // 获取已选择形状

    // 已选择形状为空

    // 判断所选形状类型，在信息栏显示形状信息

}
