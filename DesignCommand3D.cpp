#include "DesignCommand3D.h"
#include "BasicModeling.hpp"
#include "AdvanceModeling.hpp"

DesignCommand3D::DesignCommand3D(OccWidget *device, QObject *parent)
    : QObject{parent}
    , _device(device)
{
    /* TODO: Handle signals */
    /* Your code here */
    // 获取鼠标选中形体信号，执行设计操作
    connect(_device, &OccWidget::selectShapeChanged, this, &DesignCommand3D::onDeviceItemSelected);
    // 获取取消设计信号
    connect(_device, &OccWidget::endAction, this, &DesignCommand3D::onDeviceCancel);
}

/*****************************************************x
 * void Project2FaceCommand::dealWithSelection()
 *
 * TODO: 点到面的投影
 * 调用BasicModeling中投影到面功能函数获得投影点列表
 * 画出投影点以及投影线段，在侧边栏显示投影点坐标和投影距离
 * 若没有投影点，则在侧边栏显示"无法投影，请重新选择图形"信息
 * ***************************************************/
void Project2FaceCommand::dealWithSelection()
{
    Handle(AIS_InteractiveContext) context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for(context->InitSelected();context->MoreSelected();context->NextSelected())
    {
        selected.append(context->SelectedShape());
    }

    if(selected.size() != 2)
        return;

    TopoDS_Shape shape1 = selected[0];
    TopoDS_Shape shape2 = selected[1];

    QVector <gp_Pnt> points = BasicModeling::project2_face(shape1, shape2);

    if(points.size() == 0) {
        QString info = QString("无法投影，请重新选择图形\n");
        emit setDesignInfo(info);
        return;
    }

    Handle(AIS_Shape) lin = ModelMaker::make_line(points[0], points[1]);
    context->Display(lin, true);
    lin->SetColor(Quantity_NOC_YELLOW);

    QString info = QString("点：(%1, %2，%3)\n投影点：(%4, %5, %6)\n投影距离：%7\n").arg(points[0].X()).arg(points[0].Y()).arg(points[0].Z()).arg(points[1].X()).arg(points[1].Y()).arg(points[1].Y()).arg(points[1].Distance(points[0]));
    emit setDesignInfo(info);

    this->deleteLater();
}

void TransformCommand::dealWithSelection()
{
    /* Your code here */
    _device->GetContext()->InitSelected();
    if(_device->GetContext()->HasSelectedShape()) {
        Handle(AIS_InteractiveObject) Current = _device->GetContext()->SelectedInteractive();
        _device->GetManipulator()->Attach(Current);
        _device->GetView()->Update();
    } else {
        _device->GetManipulator()->Detach();
        _device->GetView()->Update();
    }
}

/*****************************************************x
 * void BoolDesignCommand::dealWithSelection()
 *
 * TODO: 几何布尔运算
 * 调用AdvanceModeling中布尔操作功能函数获得布尔操作结果形体
 * 显示结果形体
 * ***************************************************/
void BoolDesignCommand::dealWithSelection()
{
    /* Your code here */
    Handle(AIS_InteractiveContext) context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for(context->InitSelected();context->MoreSelected();context->NextSelected())
    {
        selected.append(context->SelectedShape());
    }

    if(selected.size() != 2)
        return;

    TopoDS_Shape shape1 = selected[0];
    TopoDS_Shape shape2 = selected[1];

    Handle(AIS_Shape) Ais_BoolShape = AdvanceModeling::bool_operation(boolType, shape1, shape2);

    // gp_Trsf trsf;
    // trsf.SetTranslation({200,0,0});
    // Ais_BoolShape->SetLocalTransformation(trsf);//平移变换
    context->EraseSelected(true);
    context->Display(Ais_BoolShape, true);

    this->deleteLater();
}

/*****************************************************x
 * void ChamferCommand::dealWithSelection()
 *
 * TODO: 倒角
 * 调用AdvanceModeling中倒角功能函数获得倒角结果形体
 * 显示结果形体
 * ***************************************************/
void ChamferCommand::dealWithSelection()
{
    /* Your code here */
    Handle(AIS_InteractiveContext) context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for(context->InitSelected();context->MoreSelected();context->NextSelected())
    {
        selected.append(context->SelectedShape());
    }

    if(selected.size() != 1)
        return;

    TopoDS_Shape shape = selected[0];
    Handle(AIS_Shape) Ais_ChamferShape = AdvanceModeling::chamfer(shape);
    context->EraseSelected(true);
    context->Display(Ais_ChamferShape, true);

    this->deleteLater();
}

/*****************************************************x
 * void FilletCommand::dealWithSelection()
 *
 * TODO: 圆角
 * 调用AdvanceModeling中圆角功能函数获得圆角结果形体
 * 显示结果形体
 * ***************************************************/
void FilletCommand::dealWithSelection()
{
    /* Your code here */
    Handle(AIS_InteractiveContext) context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for(context->InitSelected();context->MoreSelected();context->NextSelected())
    {
        selected.append(context->SelectedShape());
    }

    if(selected.size() != 1)
        return;

    TopoDS_Shape shape = selected[0];
    Handle(AIS_Shape) Ais_FilletShape = AdvanceModeling::fillet(shape);
    context->EraseSelected(true);
    context->Display(Ais_FilletShape, true);

    this->deleteLater();
}

/*****************************************************x
 * void TranslateCommand::dealWithSelection()
 *
 * TODO: 平移
 * 调用AdvanceModeling中平移功能函数获得平移结果形体
 * 显示结果形体
 * ***************************************************/
void TranslateCommand::dealWithSelection()
{
    /* Your code here */
    Handle(AIS_InteractiveContext) context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for(context->InitSelected();context->MoreSelected();context->NextSelected())
    {
        selected.append(context->SelectedShape());
    }

    if(selected.size() != 1)
        return;

    TopoDS_Shape shape = selected[0];
    Handle(AIS_Shape) Ais_TranslateShape = AdvanceModeling::translate(shape);
    context->Display(Ais_TranslateShape, true);

    this->deleteLater();
}

/*****************************************************x
 * void RotateCommand::dealWithSelection()
 *
 * TODO: 旋转
 * 调用AdvanceModeling中旋转功能函数获得旋转结果形体
 * 显示结果形体
 * ***************************************************/
void RotateCommand::dealWithSelection()
{
    /* Your code here */
    Handle(AIS_InteractiveContext) context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for(context->InitSelected();context->MoreSelected();context->NextSelected())
    {
        selected.append(context->SelectedShape());
    }

    if(selected.size() != 1)
        return;

    TopoDS_Shape shape = selected[0];
    Handle(AIS_Shape) Ais_TranslateShape = AdvanceModeling::rotate(shape);
    context->Display(Ais_TranslateShape, true);

    this->deleteLater();
}

/*****************************************************x
 * void ScaleCommand::dealWithSelection()
 *
 * TODO: 缩放
 * 调用AdvanceModeling中缩放功能函数获得缩放结果形体
 * 显示结果形体
 * ***************************************************/
void ScaleCommand::dealWithSelection()
{
    /* Your code here */
    Handle(AIS_InteractiveContext) context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for(context->InitSelected();context->MoreSelected();context->NextSelected())
    {
        selected.append(context->SelectedShape());
    }

    if(selected.size() != 1)
        return;

    TopoDS_Shape shape = selected[0];
    Handle(AIS_Shape) Ais_ScaleShape = AdvanceModeling::scale(shape);
    context->Display(Ais_ScaleShape, true);

    this->deleteLater();
}

/*****************************************************x
 * void MirrorCommand::dealWithSelection()
 *
 * TODO: 镜像
 * 调用AdvanceModeling中镜像功能函数获得镜像结果形体
 * 显示结果形体
 * ***************************************************/
void MirrorCommand::dealWithSelection()
{
    /* Your code here */
    Handle(AIS_InteractiveContext) context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for(context->InitSelected();context->MoreSelected();context->NextSelected())
    {
        selected.append(context->SelectedShape());
    }

    if(selected.size() != 1)
        return;

    TopoDS_Shape shape = selected[0];
    Handle(AIS_Shape) Ais_MirrorShape = AdvanceModeling::mirror(shape);
    context->Display(Ais_MirrorShape, true);

    this->deleteLater();
}

/*****************************************************x
 * void OffsetCommand::dealWithSelection()
 *
 * TODO: 偏置
 * 调用AdvanceModeling中偏置功能函数获得偏置结果形体
 * 显示结果形体
 * ***************************************************/
void OffsetCommand::dealWithSelection()
{
    /* Your code here */
    Handle(AIS_InteractiveContext) context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for(context->InitSelected();context->MoreSelected();context->NextSelected())
    {
        selected.append(context->SelectedShape());
    }

    if(selected.size() != 1)
        return;

    TopoDS_Shape shape = selected[0];
    Handle(AIS_Shape) Ais_OffsetShape = AdvanceModeling::offset(shape);
    context->Display(Ais_OffsetShape, true);

    this->deleteLater();
}
