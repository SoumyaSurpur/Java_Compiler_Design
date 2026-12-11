// Sample 10: Negative Integer Values and Unary Minus
// Tests: negative constants, unary negation (ineg), mixed signs in arithmetic
public class NegativeValues {
    public static void main(String[] args) {
        int a = -15;
        int b = 4;
        int sum = a + b;
        int diff = a - b;
        int prod = a * b;
        int quot = a / b;
        int rem = a % b;
        int neg = -sum;
        System.out.println(sum);
        System.out.println(diff);
        System.out.println(prod);
        System.out.println(quot);
        System.out.println(rem);
        System.out.println(neg);
    }
}
