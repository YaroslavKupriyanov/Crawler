<?php

namespace Shop;

interface Priced
{
    public function price(): int;
}

trait Discount
{
    public function discount(int $value): int
    {
        return $value - 1;
    }
}

class Cart implements Priced
{
    use Discount;

    public function price(): int
    {
        return 10;
    }

    private static function total(array $items): int
    {
        return array_sum($items);
    }
}

function helper($value)
{
    return $value;
}
