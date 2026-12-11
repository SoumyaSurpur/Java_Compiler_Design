// Sample 05: Modulus of Two Integers
// Tests: bipush/sipush, iload, istore, irem, invokevirtual println
public class Modulus {
    public static void main(String[] args) {
        int a = 100;
        int b = 7;
        int rem = a % b;
        System.out.println(rem);
    }
}
