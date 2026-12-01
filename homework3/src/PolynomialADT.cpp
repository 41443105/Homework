            cout << "\n請輸入多項式 1 (項數 係數1 指數1 係數2 指數2...):" << endl;
            cin >> p1;
            cout << "請輸入多項式 2 (項數 係數1 指數1 係數2 指數2...):" << endl;
            cin >> p2;
            cout << ">> 設定完成！" << endl;
            break;
        }
        case 2: {
            cout << "\n[加法結果] P1 + P2 = " << (p1 + p2) << endl;
            break;
        }
        case 3: {
            cout << "\n[減法結果] P1 - P2 = " << (p1 - p2) << endl;
            break;
        }
        case 4: {
            cout << "\n[乘法結果] P1 * P2 = " << (p1 * p2) << endl;
            break;
        }
        case 5: {
            float x;
            cout << "\n請輸入要帶入的 x 值: ";
            cin >> x;
            cout << "P1(" << x << ") = " << p1.Evaluate(x) << endl;
            cout << "P2(" << x << ") = " << p2.Evaluate(x) << endl;
            break;
        }
        case 6: {
            Polynomial<int> p3(p1);
            Polynomial<int> p4;
            p4 = p2;
            cout << "\n[深層複製測試]" << endl;
            cout << "複製建構子 P3(P1) = " << p3 << endl;
            cout << "賦值運算子 P4 = P2 = " << p4 << endl;
            break;
        }
        default: {
            cout << "\n[錯誤] 無效的選項，請重新輸入 0-6！" << endl;
            break;
        }
        }
    }

    return 0;
}
