$ErrorActionPreference = "Continue"
gcc -Wall -Wextra -std=c11 src\main.c src\lexer.c src\parser.c -o c_compiler_test.exe

$cases = @(
    @{ name="01_minimal_main";       expectOk=$true;  code="int main() { return 0; }" },
    @{ name="02_var_decl_init";      expectOk=$true;  code="int main() { int x = 42; return x; }" },
    @{ name="03_var_decl_uninit";    expectOk=$true;  code="int main() { int x; x = 7; return x; }" },
    @{ name="04_arith_precedence";   expectOk=$true;  code="int main() { int a = 2 + 3 * 4 - 6 / 2; return a; }" },
    @{ name="05_parens_override";    expectOk=$true;  code="int main() { int a = (2 + 3) * (4 - 1); return a; }" },
    @{ name="06_unary_ops";          expectOk=$true;  code="int main() { int a = -10; int b = +a; return b; }" },
    @{ name="07_multi_params";       expectOk=$true;  code="int add(int a, int b) { return a + b; } int main() { return 0; }" },
    @{ name="08_if_only";            expectOk=$true;  code="int main(int x) { if (x > 0) { return 1; } return 0; }" },
    @{ name="09_if_else";            expectOk=$true;  code="int main(int x) { if (x == 5) { return 10; } else { return 20; } }" },
    @{ name="10_nested_if";          expectOk=$true;  code="int main(int x) { if (x >= 1) { if (x <= 10) { return x; } } return 0; }" },
    @{ name="11_while_loop";         expectOk=$true;  code="int main(int n) { int s = 0; while (n > 0) { s = s + n; n = n - 1; } return s; }" },
    @{ name="12_nested_while";       expectOk=$true;  code="int main(int n) { int i = 0; while (i < n) { int j = 0; while (j < n) { j = j + 1; } i = i + 1; } return i; }" },
    @{ name="13_all_comparisons";    expectOk=$true;  code="int main(int a, int b) { if (a != b) { if (a < b) { return 1; } } return 0; }" },
    @{ name="14_line_comments";      expectOk=$true;  code="// header`nint main() { // body`n return 1; }" },
    @{ name="15_block_comments";     expectOk=$true;  code="/* multi`nline */ int main() { int x = 1; return x; }" },
    @{ name="16_nested_blocks";      expectOk=$true;  code="int main() { int x = 1; { int y = 2; x = x + y; } return x; }" },
    @{ name="17_err_missing_semi";   expectOk=$false; code="int main() { int x = 5 return x; }" },
    @{ name="18_err_missing_rparen"; expectOk=$false; code="int main() { if (1 == 1 { return 0; } }" },
    @{ name="19_err_bad_comment";    expectOk=$false; code="/* unterminated comment" },
    @{ name="20_err_unknown_char";   expectOk=$false; code="int main() { int x = @; return x; }" }
)

$tmp = Join-Path $env:TEMP "cc_suite"
New-Item -ItemType Directory -Force -Path $tmp | Out-Null
$passed = 0
foreach ($c in $cases) {
    $p = Join-Path $tmp "$($c.name).c"
    Set-Content -Path $p -Encoding ASCII -Value $c.code
    cmd /c ".\c_compiler_test.exe `"$p`" >nul 2>&1"
    $ok = ($LASTEXITCODE -eq 0)
    if ($ok -eq $c.expectOk) { $passed++ } else { Write-Host "  [FAIL] $($c.name)" }
}
Remove-Item -Recurse -Force $tmp -ErrorAction SilentlyContinue
Remove-Item c_compiler_test.exe -ErrorAction SilentlyContinue
Write-Host "=== C COMPILER TEST SUITE: $passed/$($cases.Count) passed (16 valid C programs + 4 error-detection tests) ==="

