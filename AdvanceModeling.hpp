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
#include <TopExp.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <TopoDS_Edge.hxx>
#include <BRepOffsetAPI_MakeOffsetShape.hxx>
#include <Precision.hxx>
#include <gp_Ax1.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>
#include <cmath>
#include <BRepCheck_Analyzer.hxx>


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
        TopoDS_Shape result ;

        switch ( boolType ) {
            case 0 : {
                // Fuse 
                BRepAlgoAPI_Fuse operation ( shape1 , shape2 ) ;
                if ( !operation.IsDone() ) {
                    return Handle(AIS_Shape) () ;
                }
                result = operation.Shape() ;
                break ;
            }

            case 1 : {
                // Common 
                BRepAlgoAPI_Common operation ( shape1 , shape2 ) ;
                if ( !operation.IsDone() ) {
                    return Handle(AIS_Shape) () ;
                }
                result = operation.Shape() ;
                break ;
            }

            case 2 : {
                // Cut : shape1 - shape2
                BRepAlgoAPI_Cut operation ( shape1 , shape2 ) ;
                if ( !operation.IsDone() ) {
                    return Handle(AIS_Shape) () ;
                }
                result = operation.Shape() ;
                break ;
            }

            default:
                return Handle(AIS_Shape)();
        }

        if (result.IsNull()) {
            return Handle(AIS_Shape)();
        }

        anAisBoolShape = new AIS_Shape ( result ) ;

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
        /* Your code here */
        if (shape.IsNull()) return {};
        TopTools_IndexedMapOfShape edges;
        TopExp::MapShapes(shape, TopAbs_EDGE, edges);
        if (edges.Extent() < 3) return {};
        BRepFilletAPI_MakeChamfer operation(shape);
        // 原要求未限定距离，采用等距倒角 4.0。
        operation.Add(4.0, TopoDS::Edge(edges.FindKey(3)));
        operation.Build();
        if (!operation.IsDone() || operation.Shape().IsNull()) return {};
        return new AIS_Shape(operation.Shape());
    }

    // 对指定拓扑边生成两侧距离相同的倒角。
    static Handle(AIS_Shape) chamfer(
        TopoDS_Shape shape, TopoDS_Edge edge, Standard_Real distance)
    {
        if (shape.IsNull() || edge.IsNull() || distance <= Precision::Confusion()) return {};
        TopTools_IndexedMapOfShape edges;
        TopExp::MapShapes(shape, TopAbs_EDGE, edges);
        if (!edges.Contains(edge)) return {};

        BRepFilletAPI_MakeChamfer operation(shape);
        operation.Add(distance, edge);
        operation.Build();
        if (!operation.IsDone() || operation.Shape().IsNull()) return {};
        if (!BRepCheck_Analyzer(operation.Shape()).IsValid()) return {};
        return new AIS_Shape(operation.Shape());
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

        if (shape.IsNull()) {
            return Handle (AIS_Shape) () ;
        }

        // 收集不重复的拓扑边，索引从 1 开始
        TopTools_IndexedMapOfShape edges ;
        TopExp::MapShapes ( shape , TopAbs_EDGE , edges ) ;

        if ( edges.Extent() < 3 ) {
            return Handle(AIS_Shape) () ;
        }

        // 对第 3 条边添加半径为 4.0 的圆角
        const TopoDS_Edge edge = TopoDS::Edge(edges.FindKey(3)) ;

        BRepFilletAPI_MakeFillet operation (shape) ;
        operation.Add ( 4.0 , edge ) ;
        operation.Build() ;

        if ( !operation.IsDone() ) {
            return Handle (AIS_Shape) () ;
        }

        const TopoDS_Shape result = operation.Shape() ;
        if ( result.IsNull() ) {
            return Handle (AIS_Shape) () ;
        }

        anAisFilletShape = new AIS_Shape(result) ;

        return anAisFilletShape;
    }

    // 对指定拓扑边按给定半径生成圆角。
    static Handle(AIS_Shape) fillet(
        TopoDS_Shape shape, TopoDS_Edge edge, Standard_Real radius)
    {
        if (shape.IsNull() || edge.IsNull() || radius <= Precision::Confusion()) return {};
        TopTools_IndexedMapOfShape edges;
        TopExp::MapShapes(shape, TopAbs_EDGE, edges);
        if (!edges.Contains(edge)) return {};

        BRepFilletAPI_MakeFillet operation(shape);
        operation.Add(radius, edge);
        operation.Build();
        if (!operation.IsDone() || operation.Shape().IsNull()) return {};
        if (!BRepCheck_Analyzer(operation.Shape()).IsValid()) return {};
        return new AIS_Shape(operation.Shape());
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
        /* Your code here */
        if (shape.IsNull()) return {};
        gp_Trsf transform;
        transform.SetTranslation(gp_Vec(5, 1, 6));
        BRepBuilderAPI_Transform operation(shape, transform, true);
        if (!operation.IsDone() || operation.Shape().IsNull()) return {};
        return new AIS_Shape(operation.Shape());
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
        /* Your code here */
        if (shape.IsNull()) return {};
        gp_Trsf transform;
        // 原要求允许任意角度，这里取 45 度；OCC 接受弧度。
        transform.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(5, 1, 6)), std::acos(-1.0) / 4.0);
        BRepBuilderAPI_Transform operation(shape, transform, true);
        if (!operation.IsDone() || operation.Shape().IsNull()) return {};
        return new AIS_Shape(operation.Shape());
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
        /* Your code here */
        if (shape.IsNull()) return {};
        gp_Trsf transform;
        transform.SetScale(gp_Pnt(6, 1, 5), (5 + 1 + 6) / 10.0);
        BRepBuilderAPI_Transform operation(shape, transform, true);
        if (!operation.IsDone() || operation.Shape().IsNull()) return {};
        return new AIS_Shape(operation.Shape());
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
        /* Your code here */
        if (shape.IsNull()) return {};
        gp_Trsf transform;
        // 按要求作轴对称，而非平面对称。
        transform.SetMirror(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(1, 5, 6)));
        BRepBuilderAPI_Transform operation(shape, transform, true);
        if (!operation.IsDone() || operation.Shape().IsNull()) return {};
        return new AIS_Shape(operation.Shape());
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
        /* Your code here */
        if (shape.IsNull()) return {};
        BRepOffsetAPI_MakeOffsetShape operation;
        // 学号末两位为 16，正值沿面法向向外偏置。
        operation.PerformByJoin(shape, 16.0, Precision::Confusion());
        if (!operation.IsDone() || operation.Shape().IsNull()) return {};
        return new AIS_Shape(operation.Shape());
    }
};

#endif // ADVANCEMODELING_H
