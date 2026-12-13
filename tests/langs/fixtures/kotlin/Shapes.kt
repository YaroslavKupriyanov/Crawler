package demo

import kotlin.math.max

interface Shape {
    fun area(): Double
}

data class Circle(val radius: Double) : Shape {
    override fun area(): Double {
        return 3.14 * radius * radius
    }
}

object Registry {
    private val shapes = mutableListOf<Shape>()

    fun add(shape: Shape) {
        shapes.add(shape)
    }
}

enum class Color { RED, GREEN }

suspend fun load(name: String): String {
    val label = "fun fake() {"
    return name
}

fun Circle.scaled(factor: Double): Circle {
    return Circle(radius * factor)
}
