#include "DesignCommand3D.h"
#include "BasicModeling.hpp"
#include <Standard_Failure.hxx>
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

    const auto context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for (context->InitSelected(); context->MoreSelected(); context->NextSelected()) {
        if (context->HasSelectedShape()) {
            const TopoDS_Shape shape = context->SelectedShape();
            if (!shape.IsNull()) selected.append(shape);
        }
    }
    if (selected.size() != 2) { emit setDesignInfo("请按住 Ctrl 选择一个点和一个目标形状。"); return; }
    try {
        const auto points = BasicModeling::project2_face(selected[0], selected[1]);
        if (points.size() != 2) { emit setDesignInfo("无法投影，请重新选择图形"); return; }
        QVector<Handle(AIS_Shape)> objects;
        objects.append(ModelMaker::make_point(points[1]));
        if (points[0].Distance(points[1]) > Precision::Confusion())
            objects.append(ModelMaker::make_line(points[0], points[1]));
        for (const auto& object : objects) object->SetColor(Quantity_NOC_YELLOW);
        for (const auto& object : objects) {
            context->Display(object, false);
        }
        context->UpdateCurrentViewer();
        emit setDesignInfo(QString("原始点：%1\n投影点：%2\n投影距离：%3")
            .arg(QString("(%1, %2, %3)").arg(points[0].X()).arg(points[0].Y()).arg(points[0].Z())).arg(QString("(%1, %2, %3)").arg(points[1].X()).arg(points[1].Y()).arg(points[1].Z()))
            .arg(points[0].Distance(points[1])));
        disconnect(_device, nullptr, this, nullptr);
        deleteLater();
    } catch (const Standard_Failure&) {
        emit setDesignInfo("无法投影，请重新选择图形");
    }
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

    Handle(AIS_Shape) Ais_BoolShape;
    try {
        Ais_BoolShape = AdvanceModeling::bool_operation(boolType, shape1, shape2);
    } catch (const Standard_Failure&) {
        emit setDesignInfo("布尔运算异常，原模型已保留。");
        return;
    }

    // gp_Trsf trsf;
    // trsf.SetTranslation({200,0,0});
    // Ais_BoolShape->SetLocalTransformation(trsf);//平移变换

    // 失败时保留原模型，允许重新选择
    if ( Ais_BoolShape.IsNull () || Ais_BoolShape -> Shape().IsNull() ) {
        emit setDesignInfo ("布尔运算失败，请检查所选模型。") ;
        return ;
    }

    // 空的公共部分可能是一个非空句柄，但其中没有任何顶点
    TopExp_Explorer vertices ( Ais_BoolShape->Shape() , TopAbs_VERTEX ) ;
    if ( !vertices.More() ) {
        emit setDesignInfo ("布尔运算结果为空，原模型已保存。") ;
        return ;
    }

    // 得到有效结果后，再隐藏原模型并显示新模型
    context->EraseSelected(false) ;
    context->ClearSelected(false);
    context->Display(Ais_BoolShape, true);


    emit setDesignInfo ("布尔运算完成。") ;

    disconnect(_device, nullptr, this, nullptr);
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
    const QString label = "倒角（第 3 条边，距离 4.0）";
    const auto context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for (context->InitSelected(); context->MoreSelected(); context->NextSelected()) {
        if (context->HasSelectedShape()) {
            const TopoDS_Shape shape = context->SelectedShape();
            if (!shape.IsNull()) selected.append(shape);
        }
    }
    if (selected.size() != 1) { emit setDesignInfo("请选择一个有效形体。"); return; }
    try {
        Handle(AIS_Shape) result = AdvanceModeling::chamfer(selected[0]);
        if (result.IsNull() || result->Shape().IsNull() ||
            !TopExp_Explorer(result->Shape(), TopAbs_VERTEX).More()) {
            emit setDesignInfo(label + "失败，原模型已保留。"); return;
        }
        // 运算成功后更新显示；变换命令保留原模型用于对比。
        context->EraseSelected(false);
        context->ClearSelected(false);
        context->Display(result, true);

        emit setDesignInfo(label + "完成。");
        disconnect(_device, nullptr, this, nullptr);
        deleteLater();
    } catch (const Standard_Failure&) {
        emit setDesignInfo(label + "失败，请检查形体和参数；原模型已保留。");
    }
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
    // 成功后再隐藏原模型，显示圆角结果。
    const QString label = "圆角（第 3 条边，半径 4.0）";
    const auto context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for (context->InitSelected(); context->MoreSelected(); context->NextSelected()) {
        if (context->HasSelectedShape()) {
            const TopoDS_Shape shape = context->SelectedShape();
            if (!shape.IsNull()) selected.append(shape);
        }
    }
    if (selected.size() != 1) { emit setDesignInfo("请选择一个有效形体。"); return; }
    try {
        Handle(AIS_Shape) result = AdvanceModeling::fillet(selected[0]);
        if (result.IsNull() || result->Shape().IsNull() ||
            !TopExp_Explorer(result->Shape(), TopAbs_VERTEX).More()) {
            emit setDesignInfo(label + "失败，原模型已保留。"); return;
        }
        // 运算成功后更新显示；变换命令保留原模型用于对比。
        context->EraseSelected(false);
        context->ClearSelected(false);
        context->Display(result, true);

        emit setDesignInfo(label + "完成。");
        disconnect(_device, nullptr, this, nullptr);
        deleteLater();
    } catch (const Standard_Failure&) {
        emit setDesignInfo(label + "失败，请检查形体和参数；原模型已保留。");
    }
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
    const QString label = "平移（5, 1, 6）";
    const auto context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for (context->InitSelected(); context->MoreSelected(); context->NextSelected()) {
        if (context->HasSelectedShape()) {
            const TopoDS_Shape shape = context->SelectedShape();
            if (!shape.IsNull()) selected.append(shape);
        }
    }
    if (selected.size() != 1) { emit setDesignInfo("请选择一个有效形体。"); return; }
    try {
        Handle(AIS_Shape) result = AdvanceModeling::translate(selected[0]);
        if (result.IsNull() || result->Shape().IsNull() ||
            !TopExp_Explorer(result->Shape(), TopAbs_VERTEX).More()) {
            emit setDesignInfo(label + "失败，原模型已保留。"); return;
        }
        // 运算成功后更新显示；变换命令保留原模型用于对比。
        context->ClearSelected(false);
        context->Display(result, true);

        emit setDesignInfo(label + "完成。");
        disconnect(_device, nullptr, this, nullptr);
        deleteLater();
    } catch (const Standard_Failure&) {
        emit setDesignInfo(label + "失败，请检查形体和参数；原模型已保留。");
    }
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
    const QString label = "旋转（轴方向 5, 1, 6；45°）";
    const auto context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for (context->InitSelected(); context->MoreSelected(); context->NextSelected()) {
        if (context->HasSelectedShape()) {
            const TopoDS_Shape shape = context->SelectedShape();
            if (!shape.IsNull()) selected.append(shape);
        }
    }
    if (selected.size() != 1) { emit setDesignInfo("请选择一个有效形体。"); return; }
    try {
        Handle(AIS_Shape) result = AdvanceModeling::rotate(selected[0]);
        if (result.IsNull() || result->Shape().IsNull() ||
            !TopExp_Explorer(result->Shape(), TopAbs_VERTEX).More()) {
            emit setDesignInfo(label + "失败，原模型已保留。"); return;
        }
        // 运算成功后更新显示；变换命令保留原模型用于对比。
        context->ClearSelected(false);
        context->Display(result, true);

        emit setDesignInfo(label + "完成。");
        disconnect(_device, nullptr, this, nullptr);
        deleteLater();
    } catch (const Standard_Failure&) {
        emit setDesignInfo(label + "失败，请检查形体和参数；原模型已保留。");
    }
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
    const QString label = "缩放（中心 6, 1, 5；比例 1.2）";
    const auto context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for (context->InitSelected(); context->MoreSelected(); context->NextSelected()) {
        if (context->HasSelectedShape()) {
            const TopoDS_Shape shape = context->SelectedShape();
            if (!shape.IsNull()) selected.append(shape);
        }
    }
    if (selected.size() != 1) { emit setDesignInfo("请选择一个有效形体。"); return; }
    try {
        Handle(AIS_Shape) result = AdvanceModeling::scale(selected[0]);
        if (result.IsNull() || result->Shape().IsNull() ||
            !TopExp_Explorer(result->Shape(), TopAbs_VERTEX).More()) {
            emit setDesignInfo(label + "失败，原模型已保留。"); return;
        }
        // 运算成功后更新显示；变换命令保留原模型用于对比。
        context->ClearSelected(false);
        context->Display(result, true);

        emit setDesignInfo(label + "完成。");
        disconnect(_device, nullptr, this, nullptr);
        deleteLater();
    } catch (const Standard_Failure&) {
        emit setDesignInfo(label + "失败，请检查形体和参数；原模型已保留。");
    }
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
    const QString label = "轴镜像（方向 1, 5, 6）";
    const auto context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for (context->InitSelected(); context->MoreSelected(); context->NextSelected()) {
        if (context->HasSelectedShape()) {
            const TopoDS_Shape shape = context->SelectedShape();
            if (!shape.IsNull()) selected.append(shape);
        }
    }
    if (selected.size() != 1) { emit setDesignInfo("请选择一个有效形体。"); return; }
    try {
        Handle(AIS_Shape) result = AdvanceModeling::mirror(selected[0]);
        if (result.IsNull() || result->Shape().IsNull() ||
            !TopExp_Explorer(result->Shape(), TopAbs_VERTEX).More()) {
            emit setDesignInfo(label + "失败，原模型已保留。"); return;
        }
        // 运算成功后更新显示；变换命令保留原模型用于对比。
        context->ClearSelected(false);
        context->Display(result, true);

        emit setDesignInfo(label + "完成。");
        disconnect(_device, nullptr, this, nullptr);
        deleteLater();
    } catch (const Standard_Failure&) {
        emit setDesignInfo(label + "失败，请检查形体和参数；原模型已保留。");
    }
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
    const QString label = "偏置（距离 16）";
    const auto context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for (context->InitSelected(); context->MoreSelected(); context->NextSelected()) {
        if (context->HasSelectedShape()) {
            const TopoDS_Shape shape = context->SelectedShape();
            if (!shape.IsNull()) selected.append(shape);
        }
    }
    if (selected.size() != 1) { emit setDesignInfo("请选择一个有效形体。"); return; }
    try {
        Handle(AIS_Shape) result = AdvanceModeling::offset(selected[0]);
        if (result.IsNull() || result->Shape().IsNull() ||
            !TopExp_Explorer(result->Shape(), TopAbs_VERTEX).More()) {
            emit setDesignInfo(label + "失败，原模型已保留。"); return;
        }
        // 运算成功后更新显示；变换命令保留原模型用于对比。
        context->ClearSelected(false);
        context->Display(result, true);

        emit setDesignInfo(label + "完成。");
        disconnect(_device, nullptr, this, nullptr);
        deleteLater();
    } catch (const Standard_Failure&) {
        emit setDesignInfo(label + "失败，请检查形体和参数；原模型已保留。");
    }
}
