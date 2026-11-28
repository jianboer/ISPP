#ifndef ADVANCEMODELING_H
#define ADVANCEMODELING_H

#include "ModelMaker.hpp"
#include <GeomAPI_ExtremaCurveCurve.hxx>
#include <GeomAPI_ProjectPointOnCurve.hxx>
#include <BRepAlgoAPI_Common.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepFilletAPI_MakeFillet.hxx>
#include <BRepFilletAPI_MakeChamfer.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepOffset_MakeOffset.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>


class AdvanceModeling
{
public:
    /*****************************************************
     * static Handle(AIS_Shape) bool_operation(int boolType, TopoDS_Shape shape1, TopoDS_Shape shape2)
     * 输入：int boolType 布尔算法类别
     *      TopoDS_Shape shape1 拓扑体
     *      TopoDS_Shape shape2 拓扑体
     * 输出：AIS_Shape 可交互形体
     *
     * TODO: 对两个拓扑形状进行布尔运算。
     * 判断布尔运算类型，根据不同类型选用Fuse、Common、Cut布尔算法。
     * ***************************************************/
    static Handle(AIS_Shape) bool_operation(int boolType, TopoDS_Shape shape1, TopoDS_Shape shape2) {
        Handle(AIS_Shape) anAisBoolShape;
        /* Your code here */

        return anAisBoolShape;
    }

    /*****************************************************
     * static Handle(AIS_Shape) chamfer(TopoDS_Shape shape)
     * 输入：TopoDS_Shape shape 拓扑体
     * 输出：AIS_Shape 可交互形体
     *
     * TODO: 对拓扑形状进行倒角。
     * 搜索拓扑体的第三条边，并对其进行倒角处理。
     * ***************************************************/
    static Handle(AIS_Shape) chamfer(TopoDS_Shape shape) {
        Handle(AIS_Shape) anAisChamferShape;
        /* Your code here */

        return anAisChamferShape;
    }

    /*****************************************************
     * static Handle(AIS_Shape) fillet(TopoDS_Shape shape)
     * 输入：TopoDS_Shape shape 拓扑体
     * 输出：AIS_Shape 可交互形体
     *
     * TODO: 对拓扑形状进行圆角。
     * 搜索拓扑体的第三条边，并对其进行圆角处理。
     * ***************************************************/
    static Handle(AIS_Shape) fillet(TopoDS_Shape shape) {
        Handle(AIS_Shape) anAisFilletShape;
        /* Your code here */

        return anAisFilletShape;
    }

    /*****************************************************
     * static Handle(AIS_Shape) translate(TopoDS_Shape shape)
     * 输入：TopoDS_Shape shape 任意拓扑图形
     * 输出：AIS_Shape 可交互形体
     *
     * TODO: 对所选形状进行移动。
     * 取学号后三位作为坐标创建向量。
     * 用该向量设置平移变换
     * ***************************************************/
    static Handle(AIS_Shape) translate(TopoDS_Shape shape) {
        Handle(AIS_Shape) anAisTranslateShape;
        /* Your code here */

        return anAisTranslateShape;
    }

    /*****************************************************
     * static Handle(AIS_Shape) rotate(TopoDS_Shape shape)
     * 输入：TopoDS_Shape shape 任意拓扑图形
     * 输出：AIS_Shape 可交互形体
     *
     * TODO: 对形状进行旋转。
     * 取学号末尾三位数字作为坐标实体从而创建方向D，例：假设学号以123结尾，则坐标实体为（1, 2, 3）。
     * 以全局坐标系原点和方向D创建一个坐标轴，作为旋转时的中心轴。
     * 用该中心轴和任意旋转角度设置旋转变换
     * ***************************************************/
    static Handle(AIS_Shape) rotate(TopoDS_Shape shape) {
        Handle(AIS_Shape) anAisRotateShape;
        /* Your code here */

        return anAisRotateShape;
    }

    /*****************************************************
     * static Handle(AIS_Shape) scale(TopoDS_Shape shape)
     * 输入：TopoDS_Shape shape 任意拓扑图形
     * 输出：AIS_Shape 可交互形体
     *
     * TODO: 对形状进行缩放。
     * 取学号末尾三位数字为坐标创建中心点，例：假设学号以123结尾，则点坐标为（3, 2, 1）。
     * 以该中心点对图形进行缩放，缩放比例用学号末尾三位数字计算，例如：假设学号以abc结尾，则点坐标为(a+b+c)/10.0。
     * ***************************************************/
    static Handle(AIS_Shape) scale(TopoDS_Shape shape) {
        Handle(AIS_Shape) anAisScaleShape;
        /* Your code here */

        return anAisScaleShape;
    }

    /*****************************************************
     * static Handle(AIS_Shape) mirror(TopoDS_Shape shape)
     * 输入：TopoDS_Shape shape 任意拓扑图形
     * 输出：AIS_Shape 可交互形体
     *
     * TODO: 对形状进行镜像。
     * 取学号末尾三位数字作为坐标实体从而创建方向D，例：假设学号以123结尾，则坐标实体为（2, 1, 3）。
     * 以全局坐标系原点和方向D创建一个坐标轴，作为镜像的对称轴。
     * ***************************************************/
    static Handle(AIS_Shape) mirror(TopoDS_Shape shape) {
        Handle(AIS_Shape) anAisMirrorShape;
        /* Your code here */

        return anAisMirrorShape;
    }

    /*****************************************************
     * static Handle(AIS_Shape) offset(TopoDS_Shape shape)
     * 输入：TopoDS_Shape shape 任意拓扑图形
     * 输出：AIS_Shape 可交互形体
     *
     * TODO: 对形状进行偏置。
     * 以学号最后两位数字作为偏移量，对图像进行偏移。例：假设学号以23结尾，则偏移量为23。
     * ***************************************************/
    static Handle(AIS_Shape) offset(TopoDS_Shape shape) {
        Handle(AIS_Shape) anAisOffsetShape;
        /* Your code here */

        return anAisOffsetShape;
    }
};

#endif // ADVANCEMODELING_H
