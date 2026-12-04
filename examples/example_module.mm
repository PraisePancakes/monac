export module Math;
import module Test;
import module Another;
@define X 4

template<T: std.integral, U: std.integral>
proc sealed(mut T x, U y) -> I32 {
    x += 2;
    return x + y;
}

export proc add(I32 x , I32 y) -> I32 {
    return sealed(X, y);
};